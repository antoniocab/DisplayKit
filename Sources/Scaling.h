// Display overrides apply to a vendor/product pair, not a serial number.
// Only the three scaling keys and reversible 12-byte 2x entries are editable.
#import <sys/stat.h>
#import <CommonCrypto/CommonDigest.h>

static NSString *const scaleRoot=@"/Library/Displays";
static NSString *scaleID(unsigned v,unsigned p){return fmt(@"%x-%x",v,p);}
static NSString *scalePath(unsigned v,unsigned p){
 return fmt(@"%@/Contents/Resources/Overrides/DisplayVendorID-%x/DisplayProductID-%x",scaleRoot,v,p);
}
static NSString *scaleJournal(unsigned v,unsigned p){
 return fmt(@"%@/.DisplayKit/%@.plist",scaleRoot,scaleID(v,p));
}
static NSData *scaleEntry(NSInteger w,NSInteger h){
 if(w<320||h<240||w>8192||h>8192)return nil;
 uint32_t values[]={htonl((uint32_t)w*2),htonl((uint32_t)h*2),htonl(1)};
 return [NSData dataWithBytes:values length:sizeof(values)];
}
static NSSize scaleSize(NSData *entry){
 if(![entry isKindOfClass:NSData.class]||entry.length!=12)return NSZeroSize;
 uint32_t values[3];[entry getBytes:values length:sizeof(values)];
 unsigned w=ntohl(values[0])/2,h=ntohl(values[1])/2;
 return [scaleEntry(w,h) isEqual:entry]?NSMakeSize(w,h):NSZeroSize;
}
static NSData *scaleInput(NSString *width,NSString *height){
 for(NSString *s in @[width,height])
  if(!s.length||s.length>4||[s rangeOfCharacterFromSet:
    [NSCharacterSet characterSetWithCharactersInString:@"0123456789"].invertedSet].location!=NSNotFound)return nil;
 return scaleEntry(width.integerValue,height.integerValue);
}
static NSData *scaleXML(NSDictionary *d){
 return [NSPropertyListSerialization dataWithPropertyList:d format:NSPropertyListXMLFormat_v1_0 options:0 error:nil];
}
static NSDictionary *scaleDict(NSData *data){
 if(![data isKindOfClass:NSData.class]||!data.length)return nil;
 id d=[NSPropertyListSerialization propertyListWithData:data options:0 format:NULL error:nil];
 return [d isKindOfClass:NSDictionary.class]?d:nil;
}
// Empty NSData represents an absent file. An unreadable or empty file is a conflict.
static NSData *scaleRead(NSString *path){
 struct stat st;
 if(lstat(path.fileSystemRepresentation,&st))return errno==ENOENT?NSData.data:nil;
 if(!S_ISREG(st.st_mode)||st.st_size<=0||st.st_size>65536)return nil;
 NSData *data=[NSData dataWithContentsOfFile:path];
 return data.length==st.st_size?data:nil;
}
static NSArray *scaleEntries(NSData *data,unsigned v,unsigned p){
 if(![data isKindOfClass:NSData.class]||data.length>12288)return nil;
 if(!data.length)return @[];
 NSDictionary *d=scaleDict(data);
 NSArray *entries=d[@"scale-resolutions"];
 if(d.count!=3||![@(v) isEqual:d[@"DisplayVendorID"]]||![@(p) isEqual:d[@"DisplayProductID"]]||
    ![entries isKindOfClass:NSArray.class]||entries.count>64)return nil;
 for(NSData *e in entries)if(!scaleSize(e).width)return nil;
 if([NSSet setWithArray:entries].count!=entries.count)return nil;
 return entries;
}
static NSData *scaleEncode(NSArray *entries,unsigned v,unsigned p){
 if(!entries.count)return NSData.data;
 NSData *data=scaleXML(@{@"DisplayVendorID":@(v),@"DisplayProductID":@(p),@"scale-resolutions":entries});
 return scaleEntries(data,v,p)?data:nil;
}
static NSString *scaleDigest(NSData *data){
 unsigned char bytes[CC_SHA256_DIGEST_LENGTH];CC_SHA256(data.bytes,(CC_LONG)data.length,bytes);
 NSMutableString *s=[NSMutableString string];
 for(unsigned i=0;i<sizeof(bytes);i++)[s appendFormat:@"%02x",bytes[i]];
 return s;
}

// Publish the journal first. Both sides of an interrupted rename are recoverable.
static NSDictionary *scaleState(unsigned v,unsigned p,NSData *live,NSData *journal){
 if(!v||!p||!scaleEntries(live,v,p)||!journal)return nil;
 NSData *original=live,*previous=live;
 if(journal.length){
  NSDictionary *j=scaleDict(journal);
  for(NSString *k in @[@"original",@"before",@"after"])
   if(!scaleEntries(j[k],v,p))return nil;
  if(![live isEqual:j[@"after"]]&&![live isEqual:j[@"before"]])return nil;
  original=j[@"original"];
  if([live isEqual:j[@"after"]])previous=j[@"before"];
 }
 return @{@"current":live,@"original":original,@"previous":previous,@"journal":journal};
}
static NSDictionary *scaleLoad(unsigned v,unsigned p){
 return scaleState(v,p,scaleRead(scalePath(v,p)),scaleRead(scaleJournal(v,p)));
}
static NSString *scaleGuard(NSString *path,NSData *expected){
 if(!expected.length)return fmt(@"test ! -e '%@'; ",path);
 return fmt(@"test -f '%@'; test \"$(/usr/bin/shasum -a 256 '%@' | /usr/bin/cut -d ' ' -f 1)\" = '%@'; ",path,path,scaleDigest(expected));
}
static NSString *scalePublish(NSString *path,NSData *data){
 if(!data.length)return fmt(@"/bin/rm '%@'; ",path);
 return fmt(@"t=$(/usr/bin/mktemp '%@/.dk.XXXXXX'); /bin/echo '%@' | /usr/bin/base64 -D > \"$t\"; "
  "/usr/bin/plutil -lint \"$t\" >/dev/null; /bin/chmod 644 \"$t\"; /bin/mv -f \"$t\" '%@'; t=''; ",
  path.stringByDeletingLastPathComponent,[data base64EncodedStringWithOptions:0],path);
}
// Command arguments come only from numeric IDs, fixed paths, digests and Base64.
// No display names, user text, executable helpers or paths from preferences.
static NSString *scaleCommand(unsigned v,unsigned p,NSDictionary *state,NSData *target){
 NSData *live=state[@"current"],*journal=state[@"journal"];
 if(!state||![scaleState(v,p,live,journal) isEqual:state]||!scaleEntries(target,v,p)||[target isEqual:live])return nil;
 NSString *path=scalePath(v,p),*backup=scaleJournal(v,p);
 NSData *record=scaleXML(@{@"original":state[@"original"],@"before":live,@"after":target});
 if(!record||record.length>65536)return nil;
 NSMutableString *s=[@"set -eu; umask 022; t=''; " mutableCopy];
 for(NSString *file in @[backup,path]){
  NSString *dir=@"";
  for(NSString *part in file.pathComponents){
   dir=[dir stringByAppendingPathComponent:part];
   [s appendFormat:@"test ! -L '%@'; ",dir];
   if([dir isEqual:file])break;
   if([dir isEqual:@"/"]||[dir isEqual:@"/Library"])continue;
   [s appendFormat:@"if test ! -d '%@'; then /bin/mkdir '%@'; fi; "
    "test \"$(/usr/bin/stat -f '%%u:%%Lp' '%@')\" = '0:755'; ",dir,dir,dir];
  }
 }
 NSString *lock=[backup stringByAppendingString:@".lock"];
 [s appendFormat:@"/bin/mkdir '%@'; trap 'if test -n \"$t\"; then /bin/rm -f \"$t\"; fi; /bin/rmdir \"%@\"' EXIT; ",lock,lock];
 [s appendString:scaleGuard(backup,journal)];
 [s appendString:scaleGuard(path,live)];
 [s appendString:scalePublish(backup,record)];
 [s appendString:scaleGuard(path,live)];
 [s appendString:scalePublish(path,target)];
 if([target isEqual:state[@"original"]])[s appendFormat:@"/bin/rm '%@'; ",backup];
 return s;
}
static NSString *scaleScript(NSString *command){
 NSString *escaped=[[command stringByReplacingOccurrencesOfString:@"\\" withString:@"\\\\"]
   stringByReplacingOccurrencesOfString:@"\"" withString:@"\\\""];
 return fmt(@"do shell script \"%@\" with administrator privileges",escaped);
}
