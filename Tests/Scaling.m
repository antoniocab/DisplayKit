#import "../Sources/Hardware.h"
#import "../Sources/Scaling.h"
#include <assert.h>

// Run the exact transaction logic unprivileged in a private test working directory.
static BOOL simulate(NSString *command){
 assert(command.length);
 NSString *s=[command stringByReplacingOccurrencesOfString:@"/Library/" withString:@"./Library/"];
 s=[s stringByReplacingOccurrencesOfString:@"'/Library'" withString:@"'./Library'"];
 s=[s stringByReplacingOccurrencesOfString:@"'0:755'" withString:fmt(@"'%u:755'",getuid())];
 assert(![s containsString:@"'/Library"]);
 NSTask *task=[NSTask new];task.launchPath=@"/bin/sh";task.arguments=@[@"-c",s];
 [task launch];[task waitUntilExit];return task.terminationStatus==0;
}
static NSDictionary *loadTest(unsigned v,unsigned p){
 return scaleState(v,p,scaleRead([@"." stringByAppendingString:scalePath(v,p)]),
                   scaleRead([@"." stringByAppendingString:scaleJournal(v,p)]));
}
int main(int argc,char **argv){@autoreleasepool{
 assert(argc==2&&chdir(argv[1])==0);
 umask(022);assert(!mkdir("Library",0755));
 unsigned v=0x1234,p=0xabcd;
 NSData *empty=NSData.data,*a=scaleInput(@"1920",@"1080"),*b=scaleEntry(2544,1431);
 unsigned char pixels[]={0,0,15,0,0,0,8,112,0,0,0,1};
 assert([a isEqual:[NSData dataWithBytes:pixels length:sizeof(pixels)]]);
 assert(scaleSize(b).width==2544&&scaleSize(b).height==1431);
 for(NSString *bad in @[@"",@"0",@"319",@"-500",@"1024x",@"9.5",@"8193",@"00000000001",@"4;id"])
  assert(!scaleInput(bad,@"1080"));
 assert(!scaleInput(@"1920",@"239")&&!scaleInput(@"1920",@"9999"));
 NSMutableArray *many=[NSMutableArray array];
 for(int i=0;i<64;i++)[many addObject:scaleEntry(1000+i,600)];
 assert(scaleEncode(many,v,p));
 [many addObject:a];assert(!scaleEncode(many,v,p));
 assert(!scaleState(0,p,empty,empty));
 NSData *one=scaleEncode(@[a],v,p),*two=scaleEncode(@[a,b],v,p);
 assert(!scaleEncode(@[a,a],v,p)&&!scaleEncode(@[empty],v,p));
 assert(!scaleEntries(one,v,p+1)&&!scaleEntries(one,v+1,p));
 NSMutableDictionary *foreign=[scaleDict(one) mutableCopy];foreign[@"IODisplayEDID"]=a;
 assert(!scaleState(v,p,scaleXML(foreign),empty));
 assert(!scaleState(v,p,nil,empty)&&!scaleState(v,p,one,a));
 NSDictionary *fresh=loadTest(v,p);
 NSString *install=scaleCommand(v,p,fresh,one);
 assert(!scaleCommand(v,p,fresh,empty)&&!scaleCommand(v,p,fresh,scaleXML(foreign)));
 assert(![install containsString:@"EDID"]&&[install containsString:@"DisplayVendorID-1234/DisplayProductID-abcd"]);
 assert(simulate(install)&&!simulate(install));
 NSDictionary *first=loadTest(v,p);
 assert([first[@"current"] isEqual:one]&&[first[@"original"] isEqual:empty]);
 assert(simulate(scaleCommand(v,p,first,two)));
 NSDictionary *second=loadTest(v,p);
 assert([second[@"previous"] isEqual:one]&&[second[@"original"] isEqual:empty]);
 assert(simulate(scaleCommand(v,p,second,second[@"previous"])));
 assert(simulate(scaleCommand(v,p,loadTest(v,p),empty)));
 assert([loadTest(v,p) isEqual:fresh]);
 // Pre-existing profile, removal, conflict, symlink, exact byte restoration.
 NSString *file=[@"." stringByAppendingString:scalePath(v,p)];
 NSData *binary=[NSPropertyListSerialization dataWithPropertyList:scaleDict(one) format:NSPropertyListBinaryFormat_v1_0 options:0 error:nil];
 assert([binary writeToFile:file atomically:YES]);
 NSString *edit=scaleCommand(v,p,loadTest(v,p),two);
 assert([one writeToFile:file atomically:YES]&&!simulate(edit));
 assert([binary writeToFile:file atomically:YES]&&simulate(edit));
 NSDictionary *live=loadTest(v,p);
 assert([live[@"original"] isEqual:binary]);
 assert(!scaleState(v,p,one,live[@"journal"]));
 assert(scaleState(v,p,binary,live[@"journal"]));
 assert(simulate(scaleCommand(v,p,live,empty)));
 NSDictionary *removed=loadTest(v,p);
 assert([removed[@"current"] isEqual:empty]);
 NSString *restore=scaleCommand(v,p,removed,removed[@"original"]);
 assert(!symlink("missing",file.fileSystemRepresentation)&&!simulate(restore));
 assert(!unlink(file.fileSystemRepresentation)&&simulate(restore));
 assert([scaleRead(file) isEqual:binary]);
 puts("Advanced HiDPI tests passed");
}return 0;}
