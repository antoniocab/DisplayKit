// DKPanel methods. Store visual preferences separately from Apply and Quit.
-(void)savePaper:(NSMutableDictionary *)cfg{
 if(controller.pending||!paperAvailable(self.selected)||![key(self.selected) isEqual:self.displayKey]){[self reload];return;}
 [prefs setObject:cfg forKey:paperKey(self.displayKey)];
 [controller.paper refresh:nil];
}
-(void)paperSlider:(NSSlider *)slider{
 if(controller.pending||slider.superview!=self.canvas||!CGDisplayIsOnline(self.selected)||
    ![key(self.selected) isEqual:self.displayKey])return;
 NSMutableDictionary *cfg=paperConfig(self.displayKey);
 NSInteger index=paperIndex(cfg,NSDate.date);
 DKPaperView *view=(DKPaperView *)controller.paper.windows[self.displayKey].contentView.subviews.firstObject;
 if(!index||view.preset!=index||controller.paper.paused)return;
 NSMutableArray *values=[paperValues(cfg,index) mutableCopy];
 if([values[slider.tag] integerValue]==slider.integerValue)return;
 values[slider.tag]=@(slider.integerValue);cfg[@(index).stringValue]=values;
 [prefs setObject:cfg forKey:paperKey(self.displayKey)];
 [view apply:values];
 NSTextField *label=(NSTextField *)[self.canvas viewWithTag:100+slider.tag];
 label.stringValue=fmt(@"%@%%",values[slider.tag]);label.toolTip=label.stringValue;
}
-(void)paperShortcut:(NSPopUpButton *)picker{
 [prefs setInteger:picker.indexOfSelectedItem forKey:@"PaperShortcut"];
 [controller.paper refresh:nil];
}
-(void)paperTime:(NSControl *)control{
 NSMutableDictionary *cfg=paperConfig(self.displayKey);
 NSMutableArray *times=[cfg[@"times"] mutableCopy];
 NSInteger i=control.tag;
 NSMutableArray *row=[times[i] mutableCopy];
 if([control isKindOfClass:NSDatePicker.class]){
  NSDateComponents *c=[NSCalendar.currentCalendar components:NSCalendarUnitHour|NSCalendarUnitMinute fromDate:[(NSDatePicker *)control dateValue]];
  row[0]=@(c.hour*60+c.minute);
 }else row[1]=@([(NSPopUpButton *)control indexOfSelectedItem]);
 times[i]=row;
 if(!paperValidSchedule(times)){NSBeep();[self reload];return;}
 cfg[@"times"]=times;[self savePaper:cfg];
}
-(NSPopUpButton *)paperPicker:(NSArray *)titles index:(NSInteger)index action:(SEL)action label:(NSString *)label{
 NSPopUpButton *picker=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(164,self.y+1,184,30) pullsDown:NO];
 [picker addItemsWithTitles:titles];[picker selectItemAtIndex:index];
 picker.target=self;picker.action=action;picker.accessibilityLabel=label;
 [self.canvas addSubview:picker];return picker;
}
-(void)paperPage{
 __weak DKPanel *weak=self;
 [self text:nameOf(self.selected) frame:NSMakeRect(22,self.y,322,22) size:14 bold:YES];self.y+=24;
 if(!paperAvailable(self.selected)){
  [self note:L(@"Paper Mode requires a unique display in extended mode.")];return;
 }
 NSMutableDictionary *cfg=paperConfig(self.displayKey);
 NSInteger index=paperIndex(cfg,NSDate.date);
 BOOL scheduled=[cfg[@"scheduled"] boolValue];
 NSArray *names=paperNames();
 for(NSInteger i=1;i<=6;i++){
  NSRect frame=NSMakeRect(20+168*((i-1)%2),self.y,160,34);
  DKButton *b=[self make:names[i] icon:nil frame:frame action:^{
   controller.paper.paused=NO;cfg[@"scheduled"]=@NO;cfg[@"preset"]=@(i);[weak savePaper:cfg];
  }];
  b.wantsLayer=YES;b.layer.cornerRadius=9;
  b.layer.backgroundColor=(index==i?[NSColor.controlAccentColor colorWithAlphaComponent:.19]:NSColor.quaternaryLabelColor).CGColor;
  b.accessibilityLabel=names[i];b.state=index==i;
  DKSymbol *dot=[[DKSymbol alloc]initWithFrame:NSMakeRect(6,7,20,20)];
  dot.image=glyph(index==i?@"checkmark.circle.fill":@"circle.fill");dot.contentTintColor=paperColor(i);
  [dot setAccessibilityElement:NO];[b addSubview:dot];
  if(i%2==0)self.y+=40;
 }
 [self row:names[0] symbol:index||scheduled?@"power":@"checkmark.circle.fill" next:NO action:^{
  cfg[@"scheduled"]=@NO;cfg[@"preset"]=@0;[weak savePaper:cfg];
 }];
 if(index){
  [self line];
  NSArray *values=paperValues(cfg,index);
  DKPaperView *view=(DKPaperView *)controller.paper.windows[self.displayKey].contentView.subviews.firstObject;
  if(!view.backdrop)[self note:L(@"Basic tint only. Grayscale is unavailable on this system.")];
  for(int i=0;i<values.count;i++){
   NSString *title=paperControls()[i];
   [self text:title frame:NSMakeRect(22,self.y+6,107,21) size:13 bold:NO];
   NSSlider *slider=[NSSlider sliderWithValue:[values[i] doubleValue] minValue:0 maxValue:paperMax[i] target:self action:@selector(paperSlider:)];
   slider.tag=i;slider.continuous=YES;slider.enabled=!controller.paper.paused&&(i!=3||view.backdrop);slider.frame=NSMakeRect(132,self.y+2,166,25);
   slider.accessibilityLabel=title;[self.canvas addSubview:slider];
   NSTextField *label=[self text:fmt(@"%@%%",values[i]) frame:NSMakeRect(300,self.y+6,46,21) size:12 bold:NO];
   label.alignment=NSTextAlignmentRight;label.tag=100+i;
   self.y+=30;
  }
  [self row:L(@"Reset Preset") symbol:@"arrow.counterclockwise" next:NO action:^{
   [cfg removeObjectForKey:@(index).stringValue];[weak savePaper:cfg];
  }];
 }
 [self line];
 if(controller.paper.windows.count){
  [self row:controller.paper.paused?L(@"Resume Paper Mode on All Displays"):L(@"True Color on All Displays")
   symbol:controller.paper.paused?@"play.circle":@"pause.circle" next:NO action:^{[controller.paper toggle];}];
 }
 [self text:L(@"Shortcut") frame:NSMakeRect(22,self.y+6,134,22) size:13 bold:NO];
 [self paperPicker:@[@"⌃⌥⌘⎋",@"⌃⌥⌘P",names[0]] index:MIN(2,MAX(0,[prefs integerForKey:@"PaperShortcut"])) action:@selector(paperShortcut:) label:L(@"Shortcut")];self.y+=34;
 if(controller.paper.windows.count&&controller.paper.registered!=2&&!controller.paper.shortcut)
  [self note:L(@"Shortcut unavailable. Choose another shortcut.")];
 [self line];
 [self row:L(@"Daily Schedule") symbol:scheduled?@"checkmark.circle.fill":@"clock" next:NO action:^{
  cfg[@"scheduled"]=@(!scheduled);[weak savePaper:cfg];
 }];
 if(scheduled){
  [self note:L(@"Keep times in order. Selecting a preset above returns to manual mode.")];
  for(int i=0;i<4;i++){
   NSArray *row=cfg[@"times"][i];int t=[row[0] intValue];
   NSDatePicker *time=[[NSDatePicker alloc]initWithFrame:NSMakeRect(22,self.y+2,130,26)];
   time.datePickerStyle=NSDatePickerStyleTextFieldAndStepper;time.datePickerElements=NSDatePickerElementFlagHourMinute;
   time.dateValue=[NSCalendar.currentCalendar dateBySettingHour:t/60 minute:t%60 second:0 ofDate:NSDate.date options:NSCalendarMatchNextTime];
   time.tag=i;time.target=self;time.action=@selector(paperTime:);time.accessibilityLabel=fmt(L(@"Start time %d"),i+1);
   [self.canvas addSubview:time];
   [self paperPicker:names index:[row[1] integerValue] action:@selector(paperTime:) label:fmt(L(@"Preset %d"),i+1)].tag=i;
   self.y+=33;
  }
 }
 [self note:L(@"Experimental color filters. Quitting removes effects and stops the schedule. Your settings are saved.")];
}
