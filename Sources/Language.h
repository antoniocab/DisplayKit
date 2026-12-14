#import <Foundation/Foundation.h>

static NSString *languageChoice(void){
 NSString *choice=[NSUserDefaults.standardUserDefaults stringForKey:@"DisplayKitLanguage"];
 return [choice isEqual:@"es"]||[choice isEqual:@"en"]?choice:@"system";
}
static NSString *resolveLanguage(NSString *choice,NSArray<NSString *> *languages){
 if([choice isEqual:@"es"]||[choice isEqual:@"en"])return choice;
 for(NSString *tag in languages){
  NSString *code=[tag.lowercaseString componentsSeparatedByCharactersInSet:[NSCharacterSet characterSetWithCharactersInString:@"-_"]].firstObject;
  if([code isEqual:@"es"]||[code isEqual:@"en"])return code;
 }
 return @"en";
}
static NSString *appLanguage(void){
 static NSArray *languages;
 static dispatch_once_t once;
 dispatch_once(&once,^{languages=NSLocale.preferredLanguages;});
 return resolveLanguage(languageChoice(),languages);
}
// Use an explicit language bundle so that reopening the menu reflects a change immediately.
static NSString *L(NSString *key) NS_FORMAT_ARGUMENT(1);
static NSString *L(NSString *key){
 static NSDictionary *bundles;
 static dispatch_once_t once;
 dispatch_once(&once,^{
  NSMutableDictionary *available=[NSMutableDictionary dictionary];
  for(NSString *code in @[@"en",@"es"]){
   NSString *path=[NSBundle.mainBundle.resourcePath stringByAppendingPathComponent:[code stringByAppendingString:@".lproj"]];
   if(path)available[code]=[NSBundle bundleWithPath:path];
  }
  bundles=[available copy];
 });
 return [bundles[appLanguage()] localizedStringForKey:key value:key table:@"Localizable"]?:key;
}
