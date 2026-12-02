# Reload geometry and physical presentation

[Research overview](COJ_RELOAD_OWNERSHIP.md) · [Research index](../README.md#exact-game-research) · [Validation](../VALIDATION.md)

Exact-game research for the reference Steam Call of Juarez (2006) build. The [reference archive and scope](COJ_RELOAD_OWNERSHIP.md#current-regression-boundary) apply to these findings. Earlier candidate observations retain their recorded scope.

## Offline cylinder and loading-gate geometry

The shipped D3D9 meshes have separate animated loading parts and six modeled
rear chamber-mouth rings, but no named insertion sockets or individual cartridge
nodes. Mesh identity remains mandatory before interpreting these model frames:

| Model | Mesh SHA-256 | Cylinder / gate elements |
| --- | --- | --- |
| ColtPeacemaker | `0df76de44edefcba8ea640b85f119d5dbd20a31c1d2df7d1ab1e1c909aff63f0` | `ColtDrum` / `ColtLock` |
| ColtFrontier | `6d4577416a2c775783bed8294c3d72b3cf966381a5c2e6779a23761f3ded6044` | `GunDrum` / `GunLoader` |

Cylinder-local centimetre candidates measured from rear-face geometry are
Peacemaker `(-1.234718, -0.712462, -2.383278)` and Frontier
`(-1.185826, -0.010422, -2.010485)`. Their mouth-edge radii are about 0.593 cm
and 0.519 cm. These are geometric observations, not interaction tolerances or
proof of gate clearance. The insertion approaches along cylinder-local +Z from
the rear. A future target must use the actual displayed cylinder frame, including
native accumulated phase, and a cartridge-tip trajectory rather than grip distance.

The pinned presentation inventory now reproduces all twelve original ring fits
for the six-centre Peacemaker/Frontier profiles from quantized vertices, using
XY-circle/tilted-plane residual and angular-coverage checks plus complete bind
frames. These are seeded geometric checks, not independent socket discovery or
evidence of accessible displayed clearance. Neither fit windows/radii nor a
loading-part pivot ranking is a gameplay insertion tolerance. Other models do
not inherit this mouth contract.

Ordinary reload scripts select begin frames 0–8, loop 8–16 and end 16–25 at
30 fps. Isolated native ANM sampling uses frame-domain time: frame 8 opens
`ColtLock` approximately -50 degrees about local Z and `GunLoader` approximately
-40 degrees. The Peacemaker drum also rotates in its ANM, while Frontier's drum
ANM stays identity; native `ReloadRotate` and `RotateElementWithAnim` add a
separate accumulated rotation. Peacemaker's animated gate translation differs
from its mesh bind pivot, so a bind translation combined with the opening
quaternion is not a valid demonstrated pose.

Gate accessibility, final phase composition, reload-skin/attachment coherence
and both-eye restoration require native observation before enabling physical
gate manipulation. Offline ring and animation measurements do not accept those
boundaries or establish occupied-chamber/ejection semantics.

### Base Schofield chamber presentation and unloading

In the pinned Steam `code.pak`, `WeaponPistolSchofield_A` and
`WeaponPistolSchofield_B` declare only a constructor, which calls the base
constructor without overriding its parameters. Both inherit the same mesh,
whole-clip logic and pistol ammunition storage. They share the development
motion transaction and rear guide through exact-class admission. The
`_Old` variants derive from `WeaponBullet` and keep their native route.

The original Steam `Data0.pak` member
`Data/Player/Equipment/Schofield/schofield.MSH` (SHA-256
`3ef4c3a576e4c0937c6fad2985717cbb1ff3fcce940c360263637e4290475423`)
contains `GunDrum` (element 4) and `GunReleaser` (element 5), both parented
to `GunBarrel` (element 2). Quantized positions on the negative-Z face yield
six disjoint XY rings, each with ten witnesses. Fitted radii are 0.5455–0.5458
cm and these ring centres lie near Z = −1.88 cm in drum space. The `Barrel`
muzzle marker is at −16.03 cm on this same axis, placing those rings on the
front face. The headset clip confirms front-facing guide placement was wrong.
The revised rear guide projects the same radial coordinates onto the +1.8852 cm
mesh bound. The bind mesh leaves physical case occupancy and clearance open.

The native weapon exposes one loaded count for all six chambers. The ammo skin
switches between zero and positive load. The read-only base Schofield observer
transforms the six measured front centres using the displayed drum basis. In
the waiting phase it derives an empty mask from the exact aggregate count
bracketed around that read. The same held object must own the wait ticket,
hand and inventory on both sides of the read. The presentation order starts at drum-local
`+X/+Y`, continues down the right side, then wraps up the left. The analyser
keeps it separate from measured occupancy. Placement and readability from the
rear remain unobserved in the headset.

One finished live run correlates seven native waiting samples to an
independently observed ready pose for the same base Schofield. `GunReleaser`
rotates about 68° relative to the weapon root and translates about 3.33 cm in
that frame. In the barrel frame it translates about 0.44–0.45 cm along local
`+X` with no measurable rotation. The drum's barrel-relative translation
changes by less than 0.01 cm, and its orientation follows the sampled native
phase changes. Post-overlay receipts expose the six centres and the count
mask at 0, 1, 2 and 5 loaded rounds. The same two-round count is observed at
60° and −60° with the same nominal mask. The mask therefore rotates with
the drum. To keep empty positions starting to the viewer's right, order the
displayed mouths in a non-spinning rear-view reference at the observed phase.
The observed transform alone leaves rear access and occlusion unqualified.

The original `PawnInventory.AddAmmo(Weapon, boolean)` previews availability
with `true`. Its write branch caps removal by reserve headroom, subtracts from
the weapon and credits the matching reserve as two separate writes. The normal
`Weapon.InvokeAddAmmo` pickup route rejects owned weapons. An explicit unload
for a held Schofield uses the pinned native transfer once in the explicit
motion candidate. It checks the retained waiting owner, exact pistol
counter and headroom before entering the call and compares both backing
counts afterward. With insufficient headroom it declines the entire request.
An interruption can occur between the two native writes. When a callback or
readback invalidates the operation, the helper quarantines that instance and
withholds further insertion, keepalive and retries. A retained-body veto
prevents a late ammunition transfer even after the wait ticket is lost and
allows an ordinary subsequent native reload after the borrowed body retires.
The lab exercises the original transfer and storage bytecode with engine
callbacks modelled.

The VR interaction takes its cue from public game manuals that describe
tilting a revolver back to empty it and using a separate wrist flick to close.
Call of Juarez uses its tracked aim elevation and native retained-wait
transaction. After a recognized tilt, returning through neutral and holding
briefly re-arms the down-forward close. Square remains available.
[Half-Life 2 VR manual](https://halflife2vr.com/manual/#reloading) ·
[L.A. Noire VR manual](https://media-rockstargames-com.akamaized.net/rockstargames-newsite/img/manuals/en_us/LAN_VR_DIGITAL_MANUAL_ENG.pdf)

The original public `ReloadWeapon()` only dispatches a hand when the
transferable reload count is positive. The motion candidate uses the existing
protected hand request when the exact idle owner and its pending ticket
agree. A bundle accepted by the separate motion endpoint keeps the native
body alive. A forward flick or Square requests the same native close while
the retained body veto prevents a second transfer. Returning live rounds
needs reserve headroom for the entire unload. Player installs use the
ordinary whole-bundle completion path by default. The base model has scoped
live transaction evidence and the operator reports seeing the guide.

The displayed-frame observer resolves the drum and gate by native element name,
checks readback against the current controller-mapped child transaction and
rechecks JNI weapon identity after the reads. Six local mouth observations are
transformed through that actual drum frame in centimetres. This is read-only
diagnostic geometry; matching a weapon class/name does not verify mesh content
or permit a new physical loading mode.

An optional **implemented, host-tested** `post_overlay` probe now ranks the six
rederived Peacemaker/Frontier mouth centres by distance to the observed native
gate/loader **element origin**, after independent before/after native weapon/hand
identity reads. The origin may be a hinge/pivot and is **not** an established
loading-port centre. `manual_reload_geometry` records `mouth0`–`mouth5`,
`port_reference=gate_element_origin_unverified`, `port_owner_qualified`,
`port_rank` (`pivot_only`, `ambiguous`, `invalid`), `port_nearest_mouth`,
distance, runner-up, separation, axial/radial offsets in cm, and the explicit
`gate_open_confirmed=false;socket_admission=false`. Invalid, ambiguous or stale
owner/model/frame measurements never authorize a socket. The offline analyzer
parses these optional fields conservatively into `port_probe`, counts unique
pivot rankings, reports malformed combinations as `invalid_mechanical_geometry`,
and remains compatible with older evidence. Both C++ geometry and Python
analyzer have host tests; the ranking also has **bounded live observations**,
without headset validation of a usable socket. The diagnostic has no gate writer,
chamber selection or input authority.

## Measured Winchester receiver lip — observation only

The original ordinary/scoped Winchester meshes independently expose the same
eight-corner right receiver exterior lip in full-detail `GunBody` (element 1,
LOD0). Exact mesh SHA-256 identities are
`be1f0508ea41e809a413256c295ba75b02eeaf7df935c3c1dfb6e623a8ee320e`
and `a989d5c4bcaad39e250a0fcaa070c985ec832ec51e2f48e6f2d62eb580d532cd`.
This is a decoded shell/cavity boundary with each selected edge shared by two
real triangles. It supersedes pivot-distance guessing as an offline geometric
reference, **not** as a qualified runtime insertion socket.

| Corner | GunBody-local (X,Y,Z), native cm |
| --- | --- |
| 0 | (1.234539, -14.823872, -5.256762) |
| 1 | (1.234539, -20.068767, -5.249094) |
| 2 | (1.211536, -20.068767, -3.422199) |
| 3 | (1.213453, -14.846876, -3.447120) |
| 4 | (1.234539, -14.844959, -3.792179) |
| 5 | (1.234539, -14.488398, -3.792179) |
| 6 | (1.244124, -14.496066, -4.905952) |
| 7 | (1.244124, -14.821955, -4.913620) |

Ordinary source vertex cycle: 264,280,282,286,296,284,265,266; scoped:
300,316,318,322,332,320,301,302. Projected YZ extent is 5.580370 by
1.834563 cm, area 9.899701 cm². The projected area centroid with best-fit-plane
X is (1.228641,-17.347876,-4.344577) cm. The polygon is slightly nonplanar
(maximum plane residual 0.010530 cm); its measured boundary, rather than this
summary point, owns the shape. The summary is 2.656040 cm from the GunLoader
pivot and 18.516716 cm from Holder in bind geometry. These distances do not
define a tracked grip-to-mouth offset or an insertion direction.

The original `Ray_Winchester_Reload.anm` SHA-256 is
`f84455465d861479153a003f9df566f0db7e1d6ab8b580b3b8147276668f2fb5`.
The supported weapon records gunslider/gunbody/guncock/gunlock/barrel/holder/
gunloader/gunlever have equal start/end pairs for all six descriptors and stay
constant over frames 0..84. Isolated execution of the exact original engine
reader at `+0x253190` independently agrees with their decoded transforms at
nine frames (72 comparisons). This clip does not demonstrate gate opening;
declared equipment/player phase ranges remain distinct. Native resource
resolution, blending/skin callbacks and the displayed manual-wait pose still
require same-frame correlation.

At the lip centroid's YZ, a -X diagnostic inspection ray intersects GunLoader
triangle 45 behind the outer lip. The bind surface therefore blocks that access
path; empty cavity geometry cannot admit clearance. LOD1, actual cartridge
approach, tip/axis and opening phase remain unqualified. The default gesture
still compares raw support and armed controller grips within 18 cm.

The source now implements an optional, bounded `winchester_loading_geometry`
observer under the existing reload trace. Exact ordinary/scoped profiles copy
captured natural or verified displayed root, GunBody, GunLoader, Holder and
barrel frames from the retained right-hand weapon. Native identity, active/actual
ownership and player/generation bracket JNI callbacks; strict source-frame
validation rejects scale/shear rather than normalizing it into evidence. The
full eight-corner polygon follows that source's GunBody frame. Natural and
displayed observations remain separate.

Both sides of each synchronous sample must agree on native hand states,
animation IDs/clocks, manual status and ammunition observations. During an actual
held cartridge, the current displayed support-finger frame supplies the imported
mesh's axial nose-plane centre and direction, including its mesh-centre offset.
No previous-frame anchor or legacy controller-tip proxy substitutes for a missing
pinch. Displayed samples report body-local tip/axis, signed best-fit-plane distance,
nearest projected edge distance and concave-polygon inclusion. These are
diagnostics, not clearance, insertion direction or an ergonomic acceptance region.
Publication requires the same frame/generation/context, accepted stereo
submission/mirroring and successful native/graphics restoration. A suppressed
cartridge overlay removes every displayed-tip field while retaining qualified
receiver observations; failed attempts and emitted rows are bounded.
Host geometry, JNI fault and sample-qualification fixtures cover these contracts.
The evidence analyzer retains accepted and rejected observation records without
granting live or physical qualification.

The `-WinchesterReceiver` candidate uses only the exterior of the pinned lip.
A fresh predicted tip within 7 cm of the projected lip qualifies release after
valid pickup and carry. It uses the original native transfer and checks the
displayed gate independently. The original lever bounds are an asset
observation. The candidate uses Square for early closure and relies on the
native cycle when full or out of reserve. Cavity clearance remains open.

## Remington rear-mouth observer

Exact `WeaponRifleRemington` and `WeaponRifleRemingtonSawOff` rear-rim
measurements supply diagnostic GunBarrel-local centres (+1,2.98,-7.77) and
(-1,2.98,-7.77) cm. Original mesh SHA-256 values are respectively
`d086f18770302d6dd176543d417dc3f929e9ad2ce5b772b89fcfe7e930e7e596` and
`bb8ae35d14e9d34945b33477dc5ae6d226a2ebd7970730249f01dead9c5c2343`.
GunBarrel owns their animated motion. The original `WeaponRifleRemington`
dispatches firing index 0 to `WpnAttackShotgunRemingtonFireL`, whose FX resolves
`BarrelL` at positive local X. Index 1 uses `WpnAttackShotgunRemingtonFireR`
and `BarrelR` at negative local X. SawOff inherits the dispatch and preserves
the marker positions. These firing assignments give a reference for comparing
the two rear rims. The rounded rim centres leave aperture, approach and live
loading clearance unqualified.

`remington_loading_geometry` observes retained exact-class root, GunBody,
GunLock, Holder and GunBarrel frames. Ordinary Remington requires hand 0;
SawOff permits either actual armed hand and reads the opposite displayed pinch.
The JNI observation uses captured readers, verifies current native axes against
the retained source and brackets geometry/pinch with same-object native reload
traces. Both chamber counts, selected native index, reserve pools and animation
state/clocks must agree. The two spatial mouths are explicitly labelled +X/-X,
independently of the selected native ammunition index.

Pre-native and post-overlay samples stay separate. The shell's nose plane is
observed only when a cartridge is held and its opposite hand's pinch is
available. Publication requires the same frame/generation/context,
complete displayed geometry, verified native/graphics restoration and accepted
stereo submission/mirror. Suppression of the cartridge mesh removes the tip.
Attempts and publications are bounded under the existing reload-trace option.
For a queued shell in the waiting phase, the analyzer reports the tip offset in
the firing reference rim's local frame and the forward-axis cosine. Both native
reads use the held pickup index. Archived generic cartridge samples remain
available as geometry observations. A queued sample leaves compositor visibility
and physical contact unqualified.

Host geometry/sample and real-bridge JNI fixtures cover exact classes, both
SawOff hands, animated transforms, source phases, changed owners, failed JNI
callbacks, invalid bases, stale samples and suppressed meshes. Live clearance,
slot correspondence, retry/recovery and headset ergonomics remain unqualified.

The exact Sawed-Off uses the midpoint of the two predicted rear rims as its
manual loading target. A fresh shell nose within 7 cm of that centre qualifies
contact while the native wait and pickup-selected index remain valid. The rims
define a common breech region. Native selection still owns the ammunition
slot, and aperture clearance remains unqualified. The full-length Remington
uses the generic grip policy.
