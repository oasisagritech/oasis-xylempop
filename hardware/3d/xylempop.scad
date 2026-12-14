// XylemPop: logger box and padded branch clamp
// CAD drafted and rendered to STL. Not sliced or printed. Licence: CERN-OHL-P-2.0.
// Fit the piezo disc (nominal 20 mm) in the fixed jaw with coupling gel; close with an elastic band over the hooks.
include <oasis_lib.scad>
part = "all";  // "all" or one of: box-base, box-lid, jaw-sensor, jaw-back
module logger_base() {
  enc_base(118, 76, 32, glands=3);
  translate([18, 8, 2.3]) board_rails(64, 25.8);                       // ESP32-S3 DevKitC-1
  translate([22, 44, 2.3]) board_posts([[0,0],[34,0],[0,18],[34,18]]);  // microSD breakout
  translate([70, 46, 2.3]) board_posts([[0,0],[32,0],[0,17],[32,17]]);  // DS3231 module
}
module logger_lid() { enc_lid(118, 76); }

branch_d = 24;   // nominal branch diameter, 15 to 30 mm
module jaw(piezo=true) {
  difference() {
    rbox(46, 34, 16, 4);
    translate([23, -1, 16 + branch_d*0.18]) rotate([-90,0,0]) cylinder(d=branch_d, h=40);
    if (piezo) { translate([23, 17, 16 - branch_d*0.32 - 4]) cylinder(d=20.4, h=8); translate([23, 17, -1]) cylinder(d=5, h=20); }
  }
  for (x=[-5, 46]) translate([x, 10, 0]) difference() { cube([5, 14, 7]); translate([1.5, -1, 3]) cube([2, 16, 2]); }
}

if (part == "box-base") logger_base();
if (part == "box-lid") logger_lid();
if (part == "jaw-sensor") jaw(true);
if (part == "jaw-back") jaw(false);
if (part == "all") {
  translate([0, 0, 0]) logger_base();
  translate([0, 95, 0]) logger_lid();
  translate([140, 0, 0]) jaw(true);
  translate([140, 50, 0]) jaw(false);
}
