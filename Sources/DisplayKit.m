#import "Hardware.h"
#import "Auto.h"
#import "Virtual.h"
#import "Preview.h"
typedef void (^Action)(void);
@interface Controller:NSObject<NSMenuDelegate>
@property(strong) NSStatusItem *item;
@property(strong) NSMutableDictionary *virtuals,*shades,*awake;
@property(strong) NSMutableSet *known;
@property(strong) Preview *preview;
@property BOOL pending;
@property unsigned serial;
@end
static Controller *controller;
static OSStatus hotkey(EventHandlerCallRef handler,EventRef event,void *context);
static NSMenuItem *button(NSMenu *menu,NSString *name,Action action){
 NSMenuItem *i=[menu addItemWithTitle:name action:action?@selector(run:):NULL keyEquivalent:@""];
 i.target=controller;i.representedObject=[action copy];return i;
}
static NSMenu *section(NSMenu *menu,NSString *name){
 NSMenu *sub=[[NSMenu alloc]initWithTitle:name];button(menu,name,nil).submenu=sub;return sub;
}
static void divider(NSMenu *m){[m addItem:NSMenuItem.separatorItem];}
static void toggle(NSMenu *m,NSString *title,NSString *k){
 button(m,title,^{[prefs setBool:![prefs boolForKey:k] forKey:k];}).state=[prefs boolForKey:k];
}
static NSString *ask(NSString *title,NSString *initial){
 NSAlert *a=[NSAlert new];a.messageText=title;
 NSTextField *f=[[NSTextField alloc]initWithFrame:NSMakeRect(0,0,320,26)];
 f.stringValue=initial;a.accessoryView=f;[a addButtonWithTitle:@"Aceptar"];[a addButtonWithTitle:@"Cancelar"];
 [NSApp activateIgnoringOtherApps:YES];a.window.initialFirstResponder=f;
 return [a runModal]==NSAlertFirstButtonReturn?f.stringValue:nil;
}
static NSData *profile(Display d){
 NSData *p=[prefs dataForKey:[@"edid." stringByAppendingString:key(d)]];
 NSString *k=ruleKey(d);
 if(!p&&k)p=rules()[k][@"edid"];
 return matches(p,d)?p:nil;
}
static NSString *edidAutoKey(Display d){return fmt(@"auto.%@",key(d));}
static NSString *tested(Display d){return fmt(@"tested.%@",key(d));}
@implementation Controller
-(void)run:(NSMenuItem *)i{
 Action block=i.representedObject;
 if(block&&!self.pending)block();
}
-(void)start{
 self.virtuals=[NSMutableDictionary dictionary];self.shades=[NSMutableDictionary dictionary];
 self.awake=[NSMutableDictionary dictionary];self.known=[NSMutableSet set];
 self.item=[NSStatusBar.systemStatusBar statusItemWithLength:NSVariableStatusItemLength];
 self.item.button.image=[NSImage imageWithSystemSymbolName:@"display" accessibilityDescription:@"DisplayKit"];
 self.item.button.imagePosition=NSImageOnly;
 self.item.menu=[NSMenu new];self.item.menu.delegate=self;
 [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(refresh:) name:NSApplicationDidChangeScreenParametersNotification object:nil];
 for(NSString *n in @[NSWorkspaceDidWakeNotification,NSWorkspaceScreensDidWakeNotification])
  [NSWorkspace.sharedWorkspace.notificationCenter addObserver:self selector:@selector(wake:) name:n object:nil];
 InstallApplicationEventHandler(hotkey,1,((EventTypeSpec[]){{kEventClassKeyboard,kEventHotKeyPressed}}),NULL,NULL);
 [self registerKeys];
 if(jobEnabled()&&rules().count){
  NSString *error=configureJob(YES);
  if(error)notice(error);
 }
 [self refresh:nil];
}
-(void)registerKeys{
 static EventHotKeyRef refs[3];
 int keys[]={kVK_ANSI_1,kVK_ANSI_2,kVK_ANSI_3};
 for(int i=0;i<3;i++){
  if(refs[i]){UnregisterEventHotKey(refs[i]);refs[i]=NULL;}
  if([prefs boolForKey:@"keys"]&&RegisterEventHotKey(keys[i],controlKey|optionKey|cmdKey,(EventHotKeyID){'DKIT',i+1},GetApplicationEventTarget(),0,&refs[i]))
   notice(fmt(@"No se pudo reservar el atajo %d.",i+1));
 }
}
-(void)wake:(NSNotification *)n{[self.known removeAllObjects];[self refresh:nil];}
-(void)refresh:(NSNotification *)n{
 [NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(sync) object:nil];
 [self performSelector:@selector(sync) withObject:nil afterDelay:2];
}
-(void)sync{
 if(self.pending){[self refresh:nil];return;}
 NSMutableSet *connected=[NSMutableSet set];
 for(NSNumber *num in screens()){
  Display d=num.unsignedIntValue;NSString *k=key(d);[connected addObject:k];
  if([prefs boolForKey:fmt(@"awake.%@",k)]&&!self.awake[k])
   self.awake[k]=[NSProcessInfo.processInfo beginActivityWithOptions:NSActivityIdleDisplaySleepDisabled reason:@"DisplayKit"];
  NSWindow *shade=self.shades[k];
  for(NSScreen *s in NSScreen.screens)if([s.deviceDescription[@"NSScreenNumber"] isEqual:num])[shade setFrame:s.frame display:YES];
  if([self.known containsObject:k])continue;
  [self.known addObject:k];
  NSData *p=profile(d);
  if(jobEnabled()&&ruleKey(d))continue;
  if(p&&[prefs boolForKey:edidAutoKey(d)]&&[p isEqual:[prefs dataForKey:tested(d)]]){
   NSArray *dev=device(d,p);
   if(dev&&![p isEqual:dev[1]]){
    IOReturn r=IOAVServiceSetVirtualEDIDMode((__bridge CFTypeRef)dev[0],1,(__bridge CFDataRef)p);
    if(r){[prefs setBool:NO forKey:edidAutoKey(d)];notice(fmt(@"EDID automático desactivado tras error 0x%x.",r));}
   }
  }
 }
 [self.known intersectSet:connected];
 for(NSString *k in self.awake.allKeys)
  if(![connected containsObject:k]||![prefs boolForKey:fmt(@"awake.%@",k)]){
   [NSProcessInfo.processInfo endActivity:self.awake[k]];[self.awake removeObjectForKey:k];
  }
 for(NSString *k in self.shades.allKeys)if(![connected containsObject:k]){
  [self.shades[k] orderOut:nil];[self.shades removeObjectForKey:k];
 }
}
-(BOOL)confirm:(NSString *)msg undo:(BOOL (^)(void))undo{
 self.pending=YES;
 NSAlert *a=[NSAlert new];a.messageText=msg;a.informativeText=@"Sin confirmación, DisplayKit intentará deshacer el cambio en 20 segundos.";
 [a addButtonWithTitle:@"Conservar"];[a addButtonWithTitle:@"Deshacer"];
 NSTimer *timer=[NSTimer timerWithTimeInterval:20 repeats:NO block:^(NSTimer *t){[NSApp abortModal];}];
 [NSRunLoop.mainRunLoop addTimer:timer forMode:NSModalPanelRunLoopMode];
 [NSApp activateIgnoringOtherApps:YES];
 NSInteger result=[a runModal];[timer invalidate];self.pending=NO;
 if(result==NSAlertFirstButtonReturn)return YES;
 if(!undo())notice(@"No se pudo revertir. Desconecta y vuelve a conectar el monitor o reinicia el Mac.");
 return NO;
}
-(BOOL)removeRule:(NSString *)identifier{
 if(!identifier)return YES;
 if(!storeRule(identifier,nil)){notice(@"No se pudo actualizar el perfil local.");return NO;}
 if(!rules().count&&jobEnabled()){
  NSString *error=configureJob(NO);
  if(error)notice(error);
 }
 return YES;
}
-(BOOL)clearRule:(Display)d{
 NSString *k=ruleKey(d);
 if(!k)return YES;
 NSData *saved=rules()[k][@"edid"];
 if(saved&&![prefs dataForKey:fmt(@"edid.%@",key(d))])
  [prefs setObject:saved forKey:fmt(@"edid.%@",key(d))];
 return [self removeRule:k];
}
-(void)saveTarget:(Display)d{
 NSData *p=profile(d);
 NSString *identifier=identity(p);
 NSDictionary *existing=identifier?rules()[identifier]:nil;
 if(!p||(![p isEqual:[prefs dataForKey:tested(d)]]&&![p isEqual:existing[@"edid"]])){
  notice(@"Importa y confirma el EDID con Probar EDID antes de guardar.");return;
 }
 if(findDisplay(p)!=d||CGDisplayIsInMirrorSet(d)||!device(d,p)){
  notice(@"Conecta un único monitor identificable en modo extendido.");return;
 }
 NSDictionary *mode=modeInfo(current(d));
 if(!validMode(mode)){notice(@"No se pudo leer el modo actual.");return;}
 NSAlert *a=[NSAlert new];a.messageText=fmt(@"Guardar %@",nameOf(d));
 a.informativeText=fmt(@"%@\nSe usará este modo y el EDID confirmado al ejecutar Aplicar y salir. %@",modeTitle(mode),
  jobEnabled()?@"La automatización ya está activa.":@"Para automatizarlo, activa el inicio y la conexión en el menú Aplicar y salir.");
 [a addButtonWithTitle:@"Guardar"];[a addButtonWithTitle:@"Cancelar"];
 if([a runModal]!=NSAlertFirstButtonReturn)return;
 if(findDisplay(p)!=d||!sameMode(mode,modeInfo(current(d)))||!device(d,p)){
  notice(@"La conexión o el modo ha cambiado. Vuelve a intentarlo.");return;
 }
 if(!storeRule(identifier,@{@"name":nameOf(d),@"edid":p,@"mode":mode})){
  notice(@"No se pudo guardar en Application Support.");return;
 }
 [prefs setBool:NO forKey:edidAutoKey(d)];
}
-(void)targetMenu:(NSMenu *)m display:(Display)d{
 NSString *k=ruleKey(d);
 NSDictionary *saved=k?rules()[k]:nil;
 if(saved)button(m,fmt(@"Guardado · %@",modeTitle(saved[@"mode"])),nil);
 button(m,@"Elige primero el modo en el menú del monitor",nil);
 button(m,fmt(@"Guardar modo actual · %@",label(current(d))),^{[self saveTarget:d];});
 if(saved)button(m,@"Quitar de Aplicar y salir",^{[self clearRule:d];});
}
-(void)edid:(Display)d on:(BOOL)on{
 NSString *autoName=edidAutoKey(d),*test=tested(d);
 NSData *p=on?profile(d):nil;
 if(!on&&![self clearRule:d])return;
 if(!on)[prefs setBool:NO forKey:autoName];
 NSArray *dev=device(d,p);
 if(!dev||(on&&!p)){notice(@"No se ha podido identificar una única conexión externa compatible.");return;}
 id av=dev[0];
 IOReturn r=IOAVServiceSetVirtualEDIDMode((__bridge CFTypeRef)av,on,(__bridge CFDataRef)p);
 if(r){notice(fmt(@"Error de EDID 0x%x.",r));return;}
 if(on){
  [prefs setBool:NO forKey:autoName];
  if([self confirm:@"¿Conservar el EDID temporal?" undo:^BOOL{
   id target=device(d,p).firstObject?:av;
   return !IOAVServiceSetVirtualEDIDMode((__bridge CFTypeRef)target,0,NULL);
  }])[prefs setObject:p forKey:test];
 }
}
-(void)edidMenu:(NSMenu *)m display:(Display)d{
 NSData *p=profile(d);
 if(p){
  button(m,fmt(@"Perfil local · %lu bytes",(unsigned long)p.length),nil);
  button(m,@"Probar EDID…",^{[self edid:d on:YES];});
  if(jobEnabled()&&ruleKey(d))button(m,@"Automatización gestionada por Aplicar y salir",nil);
  else if([p isEqual:[prefs dataForKey:tested(d)]])toggle(m,@"Aplicar al iniciar, conectar y despertar",edidAutoKey(d));
  else button(m,@"Confirma el perfil para automatizarlo",nil);
 }
 button(m,@"Restaurar EDID y apagar automatización",^{[self edid:d on:NO];});
 divider(m);
 button(m,@"Importar perfil .bin…",^{
  NSOpenPanel *panel=NSOpenPanel.openPanel;
  if([panel runModal]!=NSModalResponseOK)return;
  NSData *data=[NSData dataWithContentsOfURL:panel.URL];
  if(!valid(data)||!device(d,data)){notice(@"EDID inválido o ajeno al monitor. Se comprueban cabecera, bloques, sumas e identidad.");return;}
  [prefs setBool:NO forKey:edidAutoKey(d)];
  if(![self clearRule:d])return;
  [prefs removeObjectForKey:tested(d)];
  [prefs setObject:data forKey:fmt(@"edid.%@",key(d))];
  notice(@"Perfil guardado. Usa Probar EDID para activarlo.");
 });
 button(m,@"Exportar EDID leído…",^{
  NSData *data=device(d,nil).lastObject;
  if(!data){notice(@"No se pudo leer el EDID.");return;}
  NSSavePanel *panel=NSSavePanel.savePanel;panel.nameFieldStringValue=@"monitor.bin";
  if([panel runModal]==NSModalResponseOK&&![data writeToURL:panel.URL atomically:YES])notice(@"No se pudo guardar el archivo.");
 });
 button(m,@"Olvidar perfil importado",^{
  if(![self clearRule:d])return;
  [prefs removeObjectForKey:fmt(@"edid.%@",key(d))];[prefs removeObjectForKey:tested(d)];[prefs setBool:NO forKey:edidAutoKey(d)];
 });
}
-(void)mode:(id)mode display:(Display)d{
 id old=current(d);
 if(!old||CGDisplaySetDisplayMode(d,MODE(mode),NULL)){notice(@"macOS rechazó el modo.");return;}
 [self confirm:@"¿Conservar este modo?" undo:^BOOL{return !CGDisplaySetDisplayMode(d,MODE(old),NULL);}];
}
-(void)modeMenu:(NSMenu *)m display:(Display)d{
 id cur=current(d);
 NSString *fav=fmt(@"favorites.%@",key(d));
 NSMutableArray *favorites=[[prefs arrayForKey:fav] mutableCopy]?:[NSMutableArray array];
 NSString *now=label(cur);
 button(m,now,nil);
 if(cur)button(m,[favorites containsObject:now]?@"★ Quitar actual de favoritos":@"☆ Guardar actual en favoritos",^{
  if([favorites containsObject:now])[favorites removeObject:now];else [favorites addObject:now];
  [prefs setObject:favorites forKey:fav];
 });
 NSString *savedKey=ruleKey(d);
 NSDictionary *target=savedKey?rules()[savedKey][@"mode"]:nil;
 NSMenu *hi=section(m,@"HiDPI"),*normal=section(m,@"Resoluciones estándar");
 for(id obj in modes(d)){
  NSString *name=label(obj);
  NSMenu *sub=retina(obj)?hi:normal;
  if([sub itemWithTitle:name])continue;
  Action change=^{[self mode:obj display:d];};
  button(sub,name,change).state=[name isEqual:now];
  if([favorites containsObject:name])button(m,fmt(@"★ %@",name),change);
  else if(target&&sameMode(target,modeInfo(obj)))button(m,fmt(@"Guardado · %@",name),change);
 }
 for(NSMenu *sub in @[hi,normal])if(!sub.numberOfItems)button(sub,@"Sin modos disponibles",nil);
}
-(void)virtualWidth:(int)w height:(int)h hz:(double)hz{
 CGVirtualDisplay *v=createVirtual(w,h,hz,++self.serial);
 if(!v||!v.displayID){notice(@"macOS rechazó esta pantalla virtual. Prueba con menos píxeles o Hz.");return;}
 self.virtuals[@(v.displayID)]=v;
}
-(void)virtualMenu:(NSMenu *)m{
 for(NSNumber *size in @[@1280,@1600,@1920,@2048,@2304,@2560]){
  int w=size.intValue,h=w*9/16;
  button(m,fmt(@"%d × %d  ·  60 Hz",w,h),^{[self virtualWidth:w height:h hz:60];});
 }
 button(m,@"Personalizar tamaño y Hz…",^{
  NSString *input=ask(@"Ancho × alto lógicos y frecuencia (Hz)",@"1920 1080 144");
  if(!input)return;
  int w,h;double hz;char extra;
  if(sscanf(input.UTF8String,"%d %d %lf %c",&w,&h,&hz,&extra)!=3){notice(@"Introduce tres números separados por espacios.");return;}
  [self virtualWidth:w height:h hz:hz];
 });
 for(NSNumber *num in self.virtuals.allKeys){
  button(m,fmt(@"Eliminar %@ · %u",nameOf(num.unsignedIntValue),num.unsignedIntValue),^{
   for(NSNumber *other in screens())if(CGDisplayMirrorsDisplay(other.unsignedIntValue)==num.unsignedIntValue)
    if(!mirror(other.unsignedIntValue,0)){notice(@"Desactiva la duplicación primero.");return;}
   [self.virtuals removeObjectForKey:num];
  });
 }
}
-(void)shade:(Display)d opacity:(double)alpha warm:(BOOL)warm{
 NSString *k=key(d);[self.shades[k] orderOut:nil];[self.shades removeObjectForKey:k];
 if(!alpha)return;
 for(NSScreen *s in NSScreen.screens)if([s.deviceDescription[@"NSScreenNumber"] unsignedIntValue]==d){
  NSWindow *window=[[NSWindow alloc]initWithContentRect:s.frame styleMask:NSWindowStyleMaskBorderless backing:NSBackingStoreBuffered defer:NO];
  window.ignoresMouseEvents=YES;window.opaque=NO;window.hasShadow=NO;
  window.backgroundColor=warm?[NSColor colorWithRed:1 green:.42 blue:.05 alpha:1]:NSColor.blackColor;
  window.alphaValue=alpha;window.level=NSStatusWindowLevel-1;
  window.collectionBehavior=NSWindowCollectionBehaviorCanJoinAllSpaces|NSWindowCollectionBehaviorFullScreenAuxiliary|NSWindowCollectionBehaviorIgnoresCycle;
  [window orderFrontRegardless];self.shades[k]=window;
 }
}
-(void)displayMenu:(NSMenu *)m display:(Display)d{
 [self modeMenu:m display:d];
 if(!CGDisplayIsBuiltin(d)&&!self.virtuals[@(d)]){
  [self edidMenu:section(m,@"EDID") display:d];
  [self targetMenu:section(m,@"Aplicar y salir") display:d];
 }
 NSMenu *mirrorMenu=section(m,@"Duplicación");
 Display old=CGDisplayMirrorsDisplay(d);
 for(NSNumber *n in [@[@0] arrayByAddingObjectsFromArray:screens()]){
  Display source=n.unsignedIntValue;
  if(source==d||(!source&&!old)||(source&&CGDisplayMirrorsDisplay(source)))continue;
  button(mirrorMenu,source?fmt(@"Mostrar imagen de %@ · %u",nameOf(source),source):@"Dejar de duplicar",^{
   if(!mirror(d,source)){notice(@"macOS rechazó la duplicación.");return;}
   [self confirm:@"¿Conservar esta duplicación?" undo:^BOOL{return mirror(d,old);}];
  }).state=old==source;
 }
 if(!mirrorMenu.numberOfItems)button(mirrorMenu,@"Crea o conecta otra pantalla",nil);
 NSMenu *light=section(m,@"Luz y tono por software");
 for(int i=0;i<5;i++){
  int percent=i*15;
  button(light,i?fmt(@"Atenuar %d %%",percent):@"Restaurar imagen",^{
   [self shade:d opacity:percent/100. warm:NO];
   if([prefs boolForKey:@"syncShade"])for(NSNumber *other in screens())
    if(other.unsignedIntValue!=d)[self shade:other.unsignedIntValue opacity:percent/100. warm:NO];
  });
 }
 button(light,@"Tono cálido",^{[self shade:d opacity:.14 warm:YES];});
 toggle(light,@"Sincronizar atenuación en todas",@"syncShade");
 NSString *awake=fmt(@"awake.%@",key(d));
 button(m,@"Evitar reposo de pantalla mientras esté conectada",^{
  [prefs setBool:![prefs boolForKey:awake] forKey:awake];[self refresh:nil];
 }).state=[prefs boolForKey:awake];
 NSMenu *pip=section(m,@"Vídeo flotante");
 for(NSNumber *fps in @[@15,@30,@60])button(pip,fmt(@"Abrir a %@ fps",fps),^{
  [self.preview stop];self.preview=[Preview new];
  [self.preview start:d fps:fps.intValue cursor:![prefs boolForKey:@"hideCursor"]];
 });
 button(pip,@"Recortar región a 30 fps…",^{
  NSString *input=ask(@"Origen X, Y, ancho y alto en puntos",@"0 0 960 540");
  if(!input)return;
  int x,y,w,h;char extra;
  if(sscanf(input.UTF8String,"%d %d %d %d %c",&x,&y,&w,&h,&extra)!=4||x<0||y<0||w<2||h<2){notice(@"Región no válida.");return;}
  [self.preview stop];self.preview=[Preview new];self.preview.crop=CGRectMake(x,y,w,h);
  [self.preview start:d fps:30 cursor:![prefs boolForKey:@"hideCursor"]];
 });
 toggle(pip,@"Ocultar puntero en el vídeo",@"hideCursor");
 button(m,@"Información de señal",^{
  id obj=current(d);
  if(obj)notice(fmt(@"%@\n%@\nBúfer de renderizado %zu × %zu\nFabricante %04X · modelo %04X\n%lu modos de macOS",nameOf(d),label(obj),CGDisplayModeGetPixelWidth(MODE(obj)),CGDisplayModeGetPixelHeight(MODE(obj)),CGDisplayVendorNumber(d),CGDisplayModelNumber(d),(unsigned long)modes(d).count));
 });
}
-(NSDictionary *)snapshot{
 NSMutableDictionary *result=[NSMutableDictionary dictionary];
 for(NSNumber *n in screens()){
  Display d=n.unsignedIntValue;NSString *k=key(d);id mode=current(d);
  if(!mode||result[k]||CGDisplayIsInMirrorSet(d))return nil;
  CGPoint p=CGDisplayBounds(d).origin;
  result[k]=@{@"x":@(p.x),@"y":@(p.y),@"mode":label(mode)};
 }
 return result.count?result:nil;
}
-(BOOL)restore:(NSDictionary *)layout{
 NSArray *ids=screens();
 if(!ids.count||layout.count!=ids.count)return NO;
 CGDisplayConfigRef conf;if(CGBeginDisplayConfiguration(&conf))return NO;
 for(NSNumber *n in ids){
  Display d=n.unsignedIntValue;NSDictionary *info=layout[key(d)];
  id mode=nil;
  for(id obj in modes(d))if([label(obj) isEqual:info[@"mode"]]){mode=obj;break;}
  if(!mode||CGConfigureDisplayWithDisplayMode(conf,d,MODE(mode),NULL)||
     CGConfigureDisplayOrigin(conf,d,[info[@"x"] intValue],[info[@"y"] intValue])){
   CGCancelDisplayConfiguration(conf);return NO;
  }
 }
 return !CGCompleteDisplayConfiguration(conf,kCGConfigureForSession);
}
-(void)loadSlot:(unsigned)slot{
 if(self.pending)return;
 NSDictionary *old=[self snapshot],*saved=[prefs dictionaryForKey:fmt(@"layout.%u",slot)];
 if(!old||![self restore:saved]){notice(@"Comprueba las pantallas, los modos disponibles y que la duplicación esté desactivada.");return;}
 [self confirm:@"¿Conservar la disposición y los modos?" undo:^BOOL{return [self restore:old];}];
}
-(void)menuNeedsUpdate:(NSMenu *)menu{
 [menu removeAllItems];
 if(self.pending){button(menu,@"Esperando confirmación…",nil);return;}
 button(menu,@"DisplayKit   /   0.3 beta",nil);
 for(NSNumber *num in screens()){
  Display d=num.unsignedIntValue;
  [self displayMenu:section(menu,fmt(@"%@  ·  %u",nameOf(d),d)) display:d];
 }
 divider(menu);
 [self virtualMenu:section(menu,@"Pantallas virtuales HiDPI")];
 NSMenu *layouts=section(menu,@"Perfiles de escritorio");
 for(unsigned i=1;i<=3;i++){
  NSString *k=fmt(@"layout.%u",i);
  if([prefs dictionaryForKey:k])button(layouts,fmt(@"Aplicar perfil %u   ⌃⌥⌘%u",i,i),^{[self loadSlot:i];});
  button(layouts,fmt(@"Guardar escritorio en perfil %u",i),^{
   NSDictionary *data=[self snapshot];
   if(data)[prefs setObject:data forKey:k];else notice(@"Se requieren pantallas identificables en modo extendido.");
  });
 }
 button(layouts,@"Activar atajos globales ⌃⌥⌘1–3",^{
  [prefs setBool:![prefs boolForKey:@"keys"] forKey:@"keys"];[self registerKeys];
 }).state=[prefs boolForKey:@"keys"];
 NSMenu *windows=section(menu,@"Vídeo de una ventana");
 for(NSNumber *fps in @[@15,@30,@60])button(windows,fmt(@"Elegir ventana · %@ fps…",fps),^{
  [self.preview stop];self.preview=[Preview new];
  [self.preview start:0 fps:fps.intValue cursor:![prefs boolForKey:@"hideCursor"]];
 });
 if(self.preview.window.visible){
  button(menu,@"Girar vídeo 90°",^{self.preview.rotation=(self.preview.rotation+1)%4;[self.preview transformVideo];});
  button(menu,@"Pantalla completa",^{[self.preview.window toggleFullScreen:nil];});
  button(menu,@"Invertir vídeo horizontalmente",^{
   self.preview.flipped=!self.preview.flipped;[self.preview transformVideo];
  });
  button(menu,@"Alternar ajuste y estiramiento",^{
   AVSampleBufferDisplayLayer *l=self.preview.layer;
   l.videoGravity=[l.videoGravity isEqual:AVLayerVideoGravityResize]?AVLayerVideoGravityResizeAspect:AVLayerVideoGravityResize;
  });
  button(menu,@"Cerrar vídeo",^{[self.preview stop];});
 }
 divider(menu);
 SMAppService *login=SMAppService.mainAppService;
 BOOL enabled=login.status==SMAppServiceStatusEnabled||login.status==SMAppServiceStatusRequiresApproval;
 BOOL automatic=jobEnabled();
 {
  NSMenu *autoMenu=section(menu,@"Aplicar y salir");
  NSDictionary *saved=rules();
  if(!saved.count)button(autoMenu,@"Guarda un modo desde el menú de tu monitor",nil);
  for(NSString *k in [saved.allKeys sortedArrayUsingSelector:@selector(compare:)]){
   NSDictionary *rule=saved[k];
   NSMenu *sub=section(autoMenu,fmt(@"%@ · %@",rule[@"name"],modeTitle(rule[@"mode"])));
   button(sub,fmt(@"Serie · …%@",[k substringFromIndex:k.length-4]),nil);
   button(sub,@"Quitar de Aplicar y salir",^{[self removeRule:k];});
  }
  divider(autoMenu);
  if(saved.count||automatic)button(autoMenu,@"Al iniciar sesión y conectar pantallas",^{
   NSString *error=configureJob(!automatic);
   if(!automatic&&jobEnabled()&&enabled){
    NSError *err=nil;
    if(![login unregisterAndReturnError:&err])notice(err.localizedDescription);
   }
   if(error)notice(error);
  }).state=automatic;
  if(automatic&&!jobLoaded()){
   button(autoMenu,@"Pendiente · Reintentar registro",^{
    NSString *error=configureJob(YES);if(error)notice(error);
   });
  }else if(automatic)button(autoMenu,@"Disparador cargado en macOS",nil);
  if(saved.count)button(autoMenu,@"Aplicar ahora y salir",^{
   NSTask *worker=[NSTask new];
   worker.executableURL=NSBundle.mainBundle.executableURL;worker.arguments=@[@"--apply-profiles"];
   NSError *err=nil;
   if(![worker launchAndReturnError:&err]){notice(err.localizedDescription);return;}
   [self.preview stop];[NSApp terminate:nil];
  });
  NSString *last=[prefs stringForKey:@"lastTrigger"];
  if(last){
   NSDate *date=[prefs objectForKey:@"lastTriggerDate"];
   button(autoMenu,fmt(@"%@ · %@",[NSDateFormatter localizedStringFromDate:date dateStyle:NSDateFormatterShortStyle timeStyle:NSDateFormatterShortStyle],last),nil);
  }
 }
 if(!automatic||enabled)button(menu,@"Abrir al iniciar sesión",^{
  NSError *err=nil;
  BOOL ok=enabled?[login unregisterAndReturnError:&err]:[login registerAndReturnError:&err];
  if(!ok)notice(err.localizedDescription?:@"macOS no pudo actualizar el inicio de sesión.");
  else if(login.status==SMAppServiceStatusRequiresApproval)[SMAppService openSystemSettingsLoginItems];
 }).state=enabled;
 button(menu,@"Acerca de DisplayKit",^{
  [NSApp activateIgnoringOtherApps:YES];
  [NSApp orderFrontStandardAboutPanel:nil];
 });
 button(menu,@"Salir de DisplayKit",^{[self.preview stop];[NSApp terminate:nil];});
}
@end
static OSStatus hotkey(EventHandlerCallRef handler,EventRef event,void *context){
 EventHotKeyID k;
 if(GetEventParameter(event,kEventParamDirectObject,typeEventHotKeyID,NULL,sizeof(k),NULL,&k)||k.signature!='DKIT')return eventNotHandledErr;
 [controller loadSlot:k.id];return noErr;
}
int main(int argc,char **argv){@autoreleasepool{
 if(argc==2&&!strcmp(argv[1],"--trigger"))return triggerMain();
 if(argc==2&&!strcmp(argv[1],"--apply-profiles"))return applyProfiles(NO);
 if(argc==2&&!strcmp(argv[1],"--profiles")){
  for(NSDictionary *r in rules().allValues)puts(modeTitle(r[@"mode"]).UTF8String);
  return 0;
 }
 if(argc==3&&!strcmp(argv[1],"--check")){
  NSData *p=[NSData dataWithContentsOfFile:[NSString stringWithUTF8String:argv[2]]];
  if(!valid(p))return 1;
  puts("EDID OK");return 0;
 }
 if(argc==2&&!strcmp(argv[1],"--list")){
  for(NSNumber *n in screens()){
   Display d=n.unsignedIntValue;
   printf("%u %s\n",d,label(current(d)).UTF8String);
   for(id obj in modes(d))printf("  %s\n",label(obj).UTF8String);
  }
  return 0;
 }
 [NSApplication sharedApplication];
 controller=[Controller new];[controller start];[NSApp run];
}return 0;}
