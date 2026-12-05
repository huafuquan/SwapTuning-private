// Value1 aligns different-sized fonts by baseline. With a 13pt detail label,
// that places its visual center below the native disclosure indicator.
// Keep UIKit's horizontal sizing, truncation and native accessory untouched;
// after every UIKit layout, align both label boxes to the content area's midY.
// No cached geometry or pixel offsets: rotation and row-height changes relayout.
@interface STAlignedValueCell : UITableViewCell
@end
@implementation STAlignedValueCell
- (void)layoutSubviews {
    [super layoutSubviews];
    CGFloat midY = CGRectGetMidY(self.contentView.bounds);
    for (UILabel *label in @[self.textLabel, self.detailTextLabel]) {
        CGPoint center = label.center;
        center.y = midY;
        label.center = center;
    }
}
@end
