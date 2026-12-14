#import "../Sources/Language.h"
#include <assert.h>

static NSArray *formats(NSString *s){
 NSRegularExpression *regex=[NSRegularExpression regularExpressionWithPattern:@"%[0-9lz]*[@duXxf%]" options:0 error:nil];
 NSMutableArray *result=[NSMutableArray array];
 for(NSTextCheckingResult *match in [regex matchesInString:s options:0 range:NSMakeRange(0,s.length)])
  [result addObject:[s substringWithRange:match.range]];
 return result;
}
int main(void){@autoreleasepool{
 assert([resolveLanguage(@"system",@[@"es-MX"]) isEqual:@"es"]);
 assert([resolveLanguage(@"system",@[@"fr_FR",@"en_GB"]) isEqual:@"en"]);
 assert([resolveLanguage(@"system",@[@"es_ES",@"en"]) isEqual:@"es"]);
 assert([resolveLanguage(@"system",@[@"ja"]) isEqual:@"en"]);
 assert([resolveLanguage(@"en",@[@"es"]) isEqual:@"en"]);
 assert([resolveLanguage(@"es",@[@"en"]) isEqual:@"es"]);
 NSDictionary *en=[NSDictionary dictionaryWithContentsOfFile:@"build/DisplayKit.app/Contents/Resources/en.lproj/Localizable.strings"];
 NSDictionary *es=[NSDictionary dictionaryWithContentsOfFile:@"build/DisplayKit.app/Contents/Resources/es.lproj/Localizable.strings"];
 assert(en.count>100&&en.count==es.count);
 for(NSString *key in en){
  assert([key isEqual:en[key]]&&[es[key] length]);
  assert([formats(en[key]) isEqual:formats(es[key])]);
 }
 for(NSString *lang in @[@"es",@"en",@"es"]){
  [NSUserDefaults.standardUserDefaults setVolatileDomain:@{@"DisplayKitLanguage":lang} forName:NSArgumentDomain];
  assert([appLanguage() isEqual:lang]);
  for(NSString *key in en)assert([L(key) isEqual:([lang isEqual:@"es"]?es:en)[key]]);
 }
 printf("Language tests passed (%lu translations)\n",(unsigned long)en.count);
}return 0;}
