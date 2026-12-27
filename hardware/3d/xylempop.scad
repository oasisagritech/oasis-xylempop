// XylemPop: logger box and padded branch clamp (revision 3: rounded, ribbed, lighter parts)
// CAD drafted and rendered to STL. Not sliced or printed. Licence: CERN-OHL-P-2.0.
// Fit the piezo disc (nominal 20 mm) in the fixed jaw with coupling gel; close with an elastic band over the hooks.
// Revision 3 (2026-12-18): holes, seats, fits and overall sizes are unchanged; checked with parts_check.json.
include <oasis_lib.scad>
part = "all";  // "all" or one of: box-base, box-lid, jaw-sensor, jaw-back
// ---------- revision 3 helpers ----------
// Prism with a 0.6 mm chamfer on the bed edge and a softened top edge; children() is a convex 2D shape.
module soft_prism(h, c=0.6, t=0.8) {
  hull() {
    linear_extrude(height=c) offset(delta=-c) children();
    translate([0, 0, c]) linear_extrude(height=h - c - t) children();
    translate([0, 0, h - eps]) linear_extrude(height=eps) offset(delta=-t) children();
  }
}
// Lid-post ears end in a corbel (55 degrees, prints without support) instead of running down to the bed.
module ear_relief(ix, iy, iz, wall=2.4, drop=18) {
  ox = ix + 2*wall; oy = iy + 2*wall; z0 = iz + wall - drop;
  for (p = lid_posts(ox, oy)) {
    n = p[1] < 0 ? [0, -1] : p[1] > oy ? [0, 1] : [1, 0];          // outward normal of that wall
    w = n[0] == 0 ? [p[0], n[1] < 0 ? 0 : oy] : [ox, p[1]];          // point on the wall face
    translate([w[0], w[1], 0]) rotate([0, 0, atan2(n[1], n[0])])    // local x = outward
      rotate([90, 0, 0]) linear_extrude(height=20, center=true)
        polygon([[0, -1], [0, z0], [8, z0 + 8*tan(55)], [10, z0 + 8*tan(55)], [10, -1]]);
  }
}

module logger_base() {
  difference() { enc_base(118, 76, 32, glands=3); ear_relief(118, 76, 32); }
  translate([18, 8, 2.3]) board_rails(64, 25.8);                       // ESP32-S3 DevKitC-1
  translate([22, 44, 2.3]) board_posts([[0,0],[34,0],[0,18],[34,18]]);  // microSD breakout
  translate([70, 46, 2.3]) board_posts([[0,0],[32,0],[0,17],[32,17]]);  // DS3231 module
}
module logger_lid() { enc_lid(118, 76); }

branch_d = 24;   // nominal branch diameter, 15 to 30 mm
// Jaw: the top lands slope away from the groove lips (the lips and the groove are unchanged) and two
// teardrop channels run through the body under them; rounded corners and a chamfered bed edge.
gz = 16 + branch_d*0.18;                                     // groove axis height
lip = 23 - sqrt(pow(branch_d/2, 2) - pow(gz - 16, 2));       // groove edge at the top face
module jaw_profile() {                                       // x-z section, extruded along y
  polygon([[0, 0], [46, 0], [46, 7.5], [46 - lip + 2, 16], [lip - 2, 16], [0, 7.5]]);
}
module teardrop_y(x, z, r) {                                 // channel along y, 50-degree pointed top
  translate([x, 40, z]) rotate([90, 0, 0]) linear_extrude(height=50)
    hull() { circle(r=r); translate([0, r / cos(50)]) circle(r=0.01); }
}
module jaw(piezo=true) {
  difference() {
    intersection() {
      rbox_soft(46, 34, 16, 4, top=0);
      translate([0, 34, 0]) rotate([90, 0, 0]) linear_extrude(height=34) jaw_profile();
    }
    translate([23, -1, gz]) rotate([-90,0,0]) cylinder(d=branch_d, h=40);
    if (piezo) { translate([23, 17, 16 - branch_d*0.32 - 4]) cylinder(d=20.4, h=8); translate([23, 17, -1]) cylinder(d=5, h=20); }
    for (x=[6, 40]) teardrop_y(x, 5.2, 2.6);
  }
  for (x=[-5, 46]) translate([x, 10, 0]) difference() {          // band hooks, rounded outer edges
    union() { rbox_soft(5, 14, 7, 1.5, top=0.6); translate([x < 0 ? 3 : 0, 0, 0]) cube([2, 14, 7]); }
    translate([1.5, -1, 3]) cube([2, 16, 2]);
  }
}

mat_scale() if (part == "box-base") logger_base();
mat_scale() if (part == "box-lid") logger_lid();
mat_scale() if (part == "jaw-sensor") jaw(true);
mat_scale() if (part == "jaw-back") jaw(false);
mat_scale() if (part == "all") {
  translate([0, 0, 0]) logger_base();
  translate([0, 95, 0]) logger_lid();
  translate([140, 0, 0]) jaw(true);
  translate([140, 50, 0]) jaw(false);
}
