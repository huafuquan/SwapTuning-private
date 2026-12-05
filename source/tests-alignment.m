#import <Foundation/Foundation.h>
#import <CoreGraphics/CoreGraphics.h>
// UIKit geometry shim, NOT UIKit runtime or a device screenshot.
@interface UIView:NSObject
@property CGRect bounds;
@property CGPoint center;
@end
@implementation UIView
@end
@interface UILabel:UIView
@property CGFloat fontSize;
@property NSString *text;
@end
@implementation UILabel
@end
@interface UITableViewCell:NSObject
@property UIView *contentView;
@property UILabel *textLabel;
@property UILabel *detailTextLabel;
@property UIView *nativeAccessory;
@property CGFloat width;
- (void)layoutSubviews;
@end
@implementation UITableViewCell
- (instancetype)init {if((self=[super init])){_contentView=[UIView new];_textLabel=[UILabel new];_detailTextLabel=[UILabel new];_nativeAccessory=[UIView new];}return self;}
- (void)layoutSubviews {
    // Model native Value1 baseline alignment and native accessory positioning.
    CGFloat y=CGRectGetMidY(self.contentView.bounds);
    self.textLabel.center=CGPointMake(60,y);
    self.detailTextLabel.center=CGPointMake(self.width-90,y+(self.textLabel.fontSize-self.detailTextLabel.fontSize)/2);
    self.nativeAccessory.center=CGPointMake(self.width-18,y);
}
@end
#import "Sources/HuaAlignedValueCell.h"
int main(void){@autoreleasepool{
 NSUInteger count=0;
 NSArray *texts=@[@"1GB·8个文件·1.53%·14/896 MB",@"1GB·8个文件·100.00%·1024/1024 MB",@"运行中·全部匹配·10/10",@"用量未知",@"历史·100.00%·102400/102400 MB"];
 STAlignedValueCell *cell=[STAlignedValueCell new];
 for(NSNumber *width in @[@240,@320,@375,@430,@667,@844,@320])
 for(NSNumber *height in @[@44,@60,@88,@120])
 for(NSNumber *font in @[@17,@23,@34,@53])
 for(NSString *text in texts){
 cell.width=width.doubleValue;cell.contentView.bounds=CGRectMake(0,0,width.doubleValue-36,height.doubleValue);
 cell.textLabel.fontSize=font.doubleValue;cell.detailTextLabel.fontSize=13;cell.detailTextLabel.text=text;
 [cell layoutSubviews];
 CGFloat y=CGRectGetMidY(cell.contentView.bounds);
 NSCAssert(cell.textLabel.center.y==y && cell.detailTextLabel.center.y==y,@"label centers");
 NSCAssert(cell.nativeAccessory.center.y==y,@"native accessory left untouched");
 NSCAssert(cell.detailTextLabel.center.x==cell.width-90,@"UIKit horizontal layout retained");
 [cell layoutSubviews];NSCAssert(cell.detailTextLabel.center.y==y,@"no accumulated offset");count++;
 }
 printf("PASS alignment actual source shim: %lu long/short/state/font/height/width/rotation cases; native accessory unchanged; not UIKit/device validation\n",(unsigned long)count);
}return 0;}
