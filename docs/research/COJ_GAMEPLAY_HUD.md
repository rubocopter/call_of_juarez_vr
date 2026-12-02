# Native gameplay HUD and feedback ownership

[Research overview](COJ_PC_CONTROLS_AND_HUD.md) · [Research index](../README.md#exact-game-research) · [Validation](../VALIDATION.md)

Exact-game research for the reference Steam Call of Juarez (2006) build. Candidate observations retain their recorded scope; consult current validation before inferring support.

The [source and build identity](COJ_PC_CONTROLS_AND_HUD.md#authoritative-sources) applies to these findings.

## HUD presentation boundary

The official HUD supplies compass/objective direction, player stance/stealth,
concentration availability, health, weapons, ammunition, contextual action and
horse condition. Shipped HUD components additionally own hints, objectives,
logs, direction/damage indicators, countdown and boss feedback. Subtitle setting
observation is separate from actually displaying subtitle text in the headset.

The current native-stereo pair is captured in the camera render-view hook.
`CameraStereoReticleOverlay` carries a frame identity and two weapon slots,
each with activation, two captured-eye points and a separately qualified native
no-shoot flag. The presenter draws a black/white cross or the native-signal-driven
red warning. It carries no original HUD sprite or native target identity.
Gameplay HUD recovery covers essential text and selected native wrist feedback.
It does not reproduce the complete native graphical HUD.

### Essential text owners

The essential text route is **implemented / host-tested**; floating dialogue
and encountered HUD elements have operator acceptance, while unencountered
tutorial/context transitions and broader readability remain pending. `HUDManager.sm_cMainHUDManager.m_Being` must identify the
bridge's current player. The shipped 23-element `m_aHudComponents` array assigns
index 9 to `HUD_ACTIVE_TRIGGER` and 11 to `HUD_HINT`; component instance types
are checked before reading. Interaction text comes from
`HUDActiveTrigger.m_cIcon.m_sLocalizedText`. Tutorial text follows
`HUDHint.m_cMainWindow -> UIWindowInfo.m_cInfo`, whose
`UIWindowInfoElement` inherits `UIStatic.m_sLocalizedText`. Native `SetText`
already performs localization/expression processing; observation never calls it.
The manager, components and concrete text owners must be actually visible.

The episode-one holster prompt is `E01_HT20_DrawGun` in `Data/Hints.scr`.
It is a high-priority gameplay hint, lasts until `_EVENT_WEAPON_IN_HANDS`
and leaves the game timer running. Its text uses the HUD hint reading panel
in stereo gameplay. The current panel anchors at onset and fits both eyes.
Quest readability for this prompt remains unverified on the current build.

Dialogue is independent: `LawmanGame.sm_cSettings.bSubtitles`,
`Dialog.cPlayingDialog.m_bCurrentLineVisible` and checked
`nCurrentLine/aLines` resolve `DialogLine.cCharacter`. The actor's native
`AreSubtitlesVisible` and actual `m_cSubtitle` visibility gate `sSubtitleText`.
`Text.Get(String)` resolves this shipped text identifier without replaying
`ShowSubtitle`, dialogue progression or sprite drawing. Missing owners and JNI
exceptions clear affected text and release all local/pinned references.

The game owner samples at most once per 100 ms. Three bounded UTF-16 values
(1023 code units each, surrogate-safe ellipsis on truncation) and exact eye
optics accompany the captured frame; no JNI pointer crosses threads. The
presenter caches Unicode rasters and draws finite-depth tutorial, interaction
and subtitle panels onto its own D3D11 textures after fresh world copy. Full
eye transforms/FOV retain stereo disparity and perspective under eye cant.
This recovers essential text independently of native sprite alpha/coverage.
Long text is wrapped with a bounded font/height fit; visual layout, timing and
performance still require live acceptance. Hint/interaction copies adapt isolated
LMB/RMB/SPACE BAR/SPACEBAR and explicitly delimited default campaign keys to Sense
labels, including complete Triangle hold/right-stick direction/release gestures.
The original templates use `%KEY(_ACTION_...)`; expanded text no longer carries
action identity. English key names and independently observed Spanish DirectInput
aliases are supported. Native strings, dialogue, bare letters/digits and unmapped
keys remain unchanged. Expansion preserves complete fitting gestures and UTF-16
pairs within the 1023-unit bound. Custom rebindings and other locale names remain
ambiguous/unadapted; native fading/animation styling is not reproduced. The copied
labels are host-tested, with live readability pending. Pausing hints and other
blocking UIs retain the existing flat UI/dismissal route.

### Read-only health and ammunition presentation

HUDManager's exact 23-component array supplies HUDPlayer at index 0,
HUDAmmoCounters at 1 and HUDWeapons at 7. Each component's `m_Being` and
`m_cHUDManager` must match the current player/manager; HUDPlayer's `m_cPlayer`
is checked separately. Actual manager/component/child visibility is mandatory.
HUDPlayer's `m_cHealth.m_sLocalizedText` already holds the game's normalized,
padded health percentage (including the original nonzero minimum and invalid
game-state blanking); no health calculation or UpdateHealth call is needed.

The optional wrist meter parses only this already validated visible numeric
cache, accepting up to three digits in 0–100. Shipped `HUDPlayer.UpdateHealth(FF)V`
calls `Tools.NormalizeValue`, multiplies by 100 and truncates, preserves one for
a positive fractional value that would truncate to zero, then pads the native
text. The meter adds no native health access or mutation. Percentages outside
the supported range retain numeric text without a meter; absent/hidden health
cannot borrow an ammunition or optional row. Green above 50, amber at 26–50
and red at 0–25 are VR presentation thresholds, not claims about native
`SetHealthState`, damage events or death. Reader/raster behavior is host-tested;
the added meter and text colors have no live/headset validation yet.

HUDWeapons has six `m_tAmmoCounters` and matching `m_tSlotsWeaponInfo` caches.
The shipped slot hierarchy is 2,1,0,4,3,5: left pistol, right pistol, long weapon,
dynamite, Bible/whip, bow. `m_bShowAmmo` controls whether a counter is relevant;
`m_bActiveAmmo` identifies active/actual slots. The compact card includes only
those active/actual slot totals, not the entire inactive weapon list. A slot
total is native presentation data, not a newly inferred magazine capacity.

HUDAmmoCounters has three `m_cAmmoCountersTotal` entries: rifle, shotgun, pistol.
Big/small bullet icon visibility and counter `m_fCurTextAlpha` gate their cached
localized inventory-reserve strings. Native updates own counts, fading and
permission changes. The reader copies bounded numeric text only; unexpected
layout/text or JNI errors clear status independently of compass/inventory.
No `UpdateWeapons`, `UpdateAmmoCounters`, weapon parameter factory or selection
is invoked. Full native graphical styling and protected-target feedback remain
separate boundaries. Exercised card readability, ammunition and damage-driven
health updates are operator-accepted; broader transitions remain pending.

### Read-only stance and shadow presentation

The same owned HUDPlayer supplies exactly two `m_aPoses` windows: standing at
index 0 and crouched at 1. `UpdateData` shows one and hides the other, then caches
`m_bLastStanding`. Riding/using a cannon uses the native standing icon; this is
HUD posture feedback, not an independent classification of physical HMD height.
`m_bLastHidden` means `IsInShadow` with native recognition feedback enabled.
The game applies its cached `m_fAlpha` to both pose icons. Shadow does not prove
enemy invisibility, and false does not prove detection or even that recognition
feedback is enabled.

The wrist card adds a bounded posture line, with `En sombra` only for the positive
native shadow cache. Both windows must exist with the exact UIWindow type,
exactly one must be actually visible, and the visible index must match the cache.
Pending `m_bForceUpdate`, nonfinite/transparent/out-of-range alpha, unexpected
layout or JNI failure suppress this optional line without hiding health/ammo.
No pose, shadow, recognition or HUD update methods execute. Health/ammo retains
priority within the ten-row raster limit. Host ownership/fault tests and raster
composition establish host behavior only. Encountered HUD rows have operator
acceptance; unexercised posture/shadow transitions retain physical gates.

### Native inventory and compass observation

The inventory reader observes the exact game's `PawnInventory.m_aInvSlots`
(`java.util.ArrayList`) and `m_aInvSlotsObjects` (`InvObject[]`). Each
`InventorySlot` supplies `m_nType`, `m_nIndex` and `m_cPawn`; the indexed item's
`cOwner` must identify the current player. A slot index is not a slot type.
The six selection channels use slot types `2, 1, 0, 4, 3, 5`: left pistol,
right pistol, long weapon, dynamite, Bible/whip and bow. Hands use type `7`.
Native slots `11` and `12` hold objects only in the right/left hand and are not
additional numbered equipment channels. A `WeaponWhip` instance distinguishes
whip from Bible in the shared native slot; the reader never creates equipment.

Ownership and observed permission are separate masks. Selection respects
`PlayerBeing.m_bWeaponChangeEnabled`, the single-player carry permission
`HumanBeing.m_bCanCarryWithWeaponInSingleGame` when `m_cCarriedObject` is non-null,
and `m_bPunchingEnabled` for hands. Discard uses the separate change/throw gates,
including `ArmedPlayerBeing.m_bWeaponThrowEnabled`; it is distinct from selecting
hands. The existing native input consumers remain authoritative for ammunition,
reload/attack transitions, nearby replacement, holstering and contextual execution.
An owned weapon with zero ammunition is not automatically hidden or denied.
These observed masks are not proof that a selection executed.

`ArmedPlayerBeing.CanShowWeapon` must not be invoked as an observation predicate:
its `Weapon.CanNoAmmoUse -> GetLogicParams -> GetParams` chain reaches
`LawmanModule.GetWeaponParam`, which calls `CreateWeaponParam` if its cache has no
entry. Likewise, inventory getters returning arrays allocate Java arrays.
The observation path instead bounds and reads the existing slot collection,
checks identities and reads the demonstrated permission fields. JNI exceptions
clear the affected snapshot; all local references and pinned strings are released.
No selection/update method runs, and no native reference crosses threads.

Native objective direction belongs to `HUDManager.sm_cMainHUDManager`, whose
23-component array contains `HUDCompass` at index `19`. The manager and compass
must both identify the current player, the compass's `m_cHUDManager` must identify
that manager, and the native owners must be actually visible. `HUDCompass`
provides `m_fMapAngle`, `m_vPlayerPos`, `m_vPlayerForward` and the misleadingly
named `m_vPlayerRight`: `CalculateMapAngle` fills the latter through
`BeingCamera.GetLeftVector`; `CalculateWaypointPos` subsequently flattens it to
`(-forward.z, 0, forward.x)`. Preserve this observed native left axis.

`m_cWaypointsManager.m_cWaypoints` is a `java.util.Vector` of
`HUDWaypointsManager$HUDWaypoint`. Each entry has `m_sName`, `m_vPos`,
`m_bActive`, `m_nRotorIdx` and optional `m_cLocation`. `m_nRotorIdx` is the
stable `UIRotorText$RotorTextElement.m_nIndex` identity, assigned from the
monotonic `UIRotorText._idx`; it is not a vector index. Removing a location
compacts the rotor collection without reassigning these identities. Resolve the
bounded ID-to-index relation before selecting an element. Location-backed `m_vPos`
aliases `DefLocation.m_vWorldPos`; the reader must not replay
`DefLocation.UpdateObjectPos`. The rotor collection
`m_cRotorText.m_cElements` supplies `UIRotorText$RotorTextElement.m_fAngle` and
the concrete `m_cElement`, `m_cPoint` and `m_cObjectPoint` visibility. An active
waypoint is shown only when at least one corresponding native sprite is actually
visible. Labels use the existing text owner's `m_sLocalizedText`, with the
cached waypoint name only when that text owner is absent. Bounds/type checks
precede all array/collection accesses. Observation retains up to sixteen visible
markers from a bounded collection and clears invalid/non-finite guidance.

The native bearing convention is forward `90` degrees, left `180`, right `0`.
For a bearing `a`, its horizontal world direction is
`sin(a) * nativeForward - cos(a) * nativeLeft`. Native map rotation is
`-m_fMapAngle`; that angle is
`degrees(atan2(cameraLeft.z, cameraLeft.x)) + 90 + levelSunAngle`.
The shipped `Compass` texture has `N` authored at the top; `HUD.scr` keeps
`ID_COMPASS_MAIN` visible and `ID_COMPASS_NEEDLE` initially hidden. The native
north direction follows `sin(mapAngle) * nativeLeft + cos(mapAngle) * nativeForward`.
Consequently, a wrist presentation must preserve the level's native compass
rotation and every observed objective marker, rather than infer north from XR
yaw alone. Native world coordinates remain centimetres in the game adapter;
renderer-facing dial directions and tracked surface geometry contain value data.

The game-owner observation cache is bounded to a 100 ms sampling interval and
invalidates with player generation/context loss. Reader fixtures establish
ownership, permissions, visibility, bounds, Unicode and cleanup on the host;
exercised wrist direction, readability, attachment and snap/recenter behavior
have operator acceptance. Broader objective contexts and native marker timing
retain separate live/physical gates.

### Native graphical capture

Exact native inspection identifies `CLevel` sprite traversal at RVA `0x2E680`
(vtable entry `0x2E1C98`) and `CD3DRenderer` batch flush at `0x247990`
(entry `0x3123B8`). Both take the native owner in ECX; flush additionally takes
one 32-bit stack option. The combined callback `0x1D0A30` renders world views,
then sprites, then flushes queued geometry. The present eye captures inside
`0x30FB0` therefore precede HUD drawing on that route. The sprite-only callback
`0x1D0BE0` is separate; the actual live script route is not yet accepted.

Sprite traversal is not pure: AVI servicing, callbacks and child traversal can
change state. Never recover HUD by replaying it for the second eye. A future
capture must observe the naturally scheduled pass once and remain active through
batch flush. Subtitles register independent level sprites and cannot be assumed
to be HUDManager descendants.

The candidate installs a passive, exact-build guarded observation of those two
vtable entries. Sampled begin/end events correlate sprite pass, native stereo
frame, Present sequence, thread, device generation, current render target,
viewport and blending state. Device queries require the observed native render
thread and never wait for its device lock. Original calls execute once, with
unchanged arguments; restoration preserves foreign hooks. No render target is
redirected and no sprite pass is replayed. Host tests cover forwarding and owned
restoration; live scheduling, target ownership and usable alpha/coverage still
require evidence before implementing HUD capture and composition.

The source extension adds a separate bounded HUD batch collector to the existing
native draw ingress. It retains actual sprite/flush depths and owners, native
and D3D hook epochs, native device generation versus continuity epoch, frame,
Present, thread and cached permission epoch. Unsampled nested control boundaries
remain visible independently of legacy log sampling. At most six passes and 64
state queries/records per pass observe RT0/depth/texture0/shaders, viewport/scissor
and complete RGB/separate-alpha blend, write/test/depth states before original
draw forwarding; its actual returned HRESULT completes the record. Temporary
getter references and all diagnostic locks retire before forwarding. Per-draw
permission reads only cached owner state, never the control file or formatter.
Matched closure requires a successful flush draw and unchanged witnesses; reset,
permission/identity loss, nesting, faults and overflow remain incomplete. The
collector never replenishes its budget or borrows the eye-probe namespace.
Route/original native caller remain unknown; interface addresses are not COM
alias/lifetime proofs. This extension is implemented in source with authored,
unexecuted C++ fixtures. `correlationOnly=true`, `captureAdmitted=false` and
`occlusionAdmitted=false` remain explicit. It adds no image capture, replay,
resource creation or alpha/content acceptance.

The offline resource analyzer retains these rows in a separate `hudBatch`
component, with raw line references and observed/incomplete/rejected states.
It checks the producer schema, bounded counts, exact context/closure/record
witnesses and read/draw faults inside the canonical run/build interval, while
keeping binding-pair admission and legacy components separate. Partial native
reads and aborted closure remain incomplete; malformed authority claims reject.
Interpreted parser/CLI tests establish analysis behavior only. An observed HUD
metadata component does not admit image capture, alpha, depth or physical gates.

Finished gameplay evidence now includes sampled ordered sprite traversal and
flush after a complete eye pair, with matching thread/frame, device, color RT
identity, native extent and viewport. The offline resource analyzer retains
these source-line correlations. Its original eye-probe `generation` includes
reset attempts while the HUD counter is native device generation; the old log
cannot equate those namespaces. The separate ordering component therefore stays
incomplete for generation qualification, preserving the observed metadata.
New diagnostic collection records both counters explicitly and host tests check
their separation. This does not qualify usable alpha/coverage, an independent
target, a mirror write, every script route or new headset behavior.

The captured reticle payload has one slot per hand, each with both eye points.
Both verified firearm muzzles publish simultaneously, independent of trigger
state or last shot. Unarmed tips and unpublished reload/holster rays cannot
produce a firearm mark. The right procedural whip retains its admitted ray.
Each hand must project successfully into both captured eye frusta; failure
suppresses only that hand's marker. Frame/context loss clears both. Selection
and captured two-marker transport have host coverage; the operator confirms the
exercised combined candidate's dual-reticle presentation. Exact ballistic
agreement and broader owner/tracking recovery remain separate gates.

The native red no-shoot indication is separate from reticle alignment:
`HUDCrosshairHand.CanShowDontShot` delegates to `Being.CanShowDontShot(hand)`;
`CanFireAtTarget` and `AimingAtValidTarget` are separate predicates. The eyes-only
crosshair returns false for no-shoot. Reusing the wrong owner or coloring the VR
cross merely by hit distance would give incorrect feedback. Verify that native
target selection corresponds to the current tracked weapon ray before attaching
the native warning to that ray. The implemented consumer reads HUDManager
components 3/4, validates HUDCrosshairHand/player/manager/hand identity and the
actual visibility of its `dontShoot` Sprite. It also requires native
`m_abCanFireAtTarget[hand] == false` and protected reasons 1 (friendly human) or
3 (friendly LawmanActor) from `m_anCantFireReason`. Generic valid-target and
empty-ammo states are not protection warnings.

The original `CheckIfAimingAtFriendlyTarget(int, boolean)` owns the natural
budgeted trace. Immediately after committing both `m_vLCStart`/`m_vLCEnd` vectors,
a bounded exact-class patch tags its existing local Weapon into one nullable
owner field per hand. Original instructions/branch destinations and native
trace cadence are preserved; no trace, gameplay update or draw is replayed.
The read-only consumer matches that tag to `GetActualWeaponNotEmpty(hand)`,
current in-hands firearm ownership, a non-null cached collision, age at most
0.25 seconds and the selected verified muzzle ray. Origin drift over 3 cm or
angular drift over 3 degrees suppresses the flag; these are conservative stale
presentation bounds, not gameplay range/permission tuning.
The sampled warning assessment records the rejection category, origin drift in
centimetres and normalized direction cosine. Unavailable/hidden native warnings,
wrong-hand ownership, unsupported reason, stale age and invalid geometry remain
distinct from origin/angular drift. These diagnostics do not relax either bound
or force a native trace.
The renderer draws an outlined red X at each matching captured eye point, preserving surrounding
world pixels. Unknown original class hashes still fail closed. The reader,
bytecode/JVM verification, geometry rejection, pixels and captured flag transport
are host-tested; native warning appearance/target transitions remain a visor gate.
The operator reports that the warning appears on the monitor but not in the
visor. The native-signal-driven outlined red weapon aiming cross is implemented and
host-tested in the captured-eye compositor. Its visor visibility and protected
target transitions remain pending; the earlier warning presentation was
physically rejected. No physical visibility fix is claimed.
Whip climb/grab helpers remain separate from firearm protection warnings.

## Optional native wrist feedback

The fixed HUDManager component array supplies concentration at index 10,
countdown at 17 and horse at 18. Each read checks actual visibility and matching
inherited player/manager owners independently of health/ammo.
`HUDBulletTime.m_nMode` is committed after native icon selection: 1 running,
2 cooldown, 3/4 available and 5 player not ready; modes -1/0 hide the icon.
Copy only a visible typed icon with positive cached texture alpha and matching
`m_cPlayer`; do not invoke eligibility or time queries.

`HUDCountdownTimer.UpdateText` populates exactly one of bottom/center numerical
text owners, clearing the other. It presents `int(time_to_finish)+1`; copy the
existing digits, never recalculate seconds or infer drawing permission.
`LawmanModuleSingle.OnDuelReady` starts this timer with an empty title, selecting
the center owner; duel start stops it. Require the owned timer/window, exclusive
visible numerical text and valid text alpha; malformed or ambiguous text hides
only this optional row.

`HUDHorse.UpdateHorseData` caches fatigue in `m_fLastTiredness` on the native
0-100 scale. This is fatigue, not remaining stamina. Its inherited cached
`m_nHealthLevel` preserves native percentage/feedback lag; skip pending
`m_bUpdateHealthLevel` and reset values. Require the visible typed horse/fill
icons and positive bounded texture alpha. No horse update/getter is called.
Health/ammo retain ten-row priority, followed by countdown, horse,
concentration and posture/shadow. JNI exceptions clear independently. Reader
faults and combined raster are host-tested; live transitions/readability and
concentration/duel/horse input mechanics retain distinct gates.

The same admitted caches now supply host-tested semantic wrist graphics:
concentration modes 1/2/3–4/5 map to active/cooldown/ready/unavailable glyphs;
horse health and fatigue supply separate proportional meters on their admitted
row. The game adapter owns that interpretation; neutral snapshots contain only
percentages, warning direction and discrete state. Row-capacity exhaustion,
hidden/foreign owners or faulty caches admit no decoration. No source strings
are parsed for these additions, no cooldown percentage is invented, and fatigue
is never converted into remaining stamina. These glyphs/meters are renderer-owned
presentation, not captured original sprite textures or accepted horse mechanics.

## Current acceptance and remaining work

### Critical countdown, mission notices and attack feedback

The countdown also supplies an independent head panel from `m_cTitle` and the
exclusive bottom/center digits. It follows native title/text visibility and alpha
and does not depend on the wrist facing the viewer or available health/ammo rows.
No `CountdownTimer` time query or HUD update is replayed.

Owned `HUDObjective` slot 12 exposes visible `m_cMainWindow:LUIWindowInfo;` and
`m_cInfo:LUIStatic;`. Slots 13/14 are `HUDTipObjectives`/`HUDTipLogs`, inheriting
`HUDTip.m_cText:LUIStatic;`. Copy their existing `m_sLocalizedText` only with
positive bounded `m_fCurTextAlpha` and actual visibility. Independently failing
domains cannot suppress the others. These are objective/journal notifications,
not an assertion that every campaign graphic has been recovered.

`GetHudDirectionIndicator`/`GetHudDamageIndicator` select slots 15/16. The first
inherits `HUDDamageIndicator`; each shipped layout contains six
`m_aIndicators:[LDamageIndicator;`. Read only active indicators whose owned
positioner and icon windows are visible. `StartIndicating`/`StartFading` update
the icon's cached `m_fTextureAlpha`; use that alpha without another fade clock.
`PlayerBeing.AddIndicatedDamage`/`AddIndicatedDirection` normalize the supplied
vector and encode `degrees(acos(dot2D(vector,Vector.Backward)))`, negating when
its X is negative. `Vector.Backward` is `(0,0,-1)`. The native absolute
`m_fDamageAngle` is compared against
`atan2(camera_forward.z,camera_forward.x)+90` by `UpdateIndicators`/`SetDamageAngle`.
The camera axis named forward is the view's backward axis. Native screen placement
is `(sin(relative),-cos(relative))`; its matching viewer-to-source world vector
is `(-sin(angle),0,cos(angle))`, mapped into the captured tracking basis and head
orientation. Using the supplied-vector direction instead inverts both screen
axes. Host fixtures preserve native front/back/left/right placement for both
indicator types, wrapped angles, reference yaw and physical head turns.
The semantic VR glyphs are green
for direction and red for damage; they do not capture the native
`DirectionIndicator`/`HitIndicator` textures or replay sprite traversal.

Class/layout inspection, bounded reader faults and real stereo GPU composition
are host evidence. Recovered countdown, encountered notices and corrected attack
directions now have scoped operator headset acceptance. Broader concurrent-content
readability, campaign transitions and owner loss remain gates in VALIDATION.md.

Essential hints/interactions/subtitles use read-only native owners and finite-depth
stereo presentation; encountered HUD elements and floating dialogue are
operator-accepted. Health/ammo, equipment wheel and objective wrist compass are
accepted in exercised contexts. Posture/shadow, concentration and countdown have
host tests and scoped acceptance only where encountered. Horse feedback and
special campaign transitions remain pending. Complete graphical HUD capture is
still planned; passive sprite/flush hooks do not establish usable alpha or live
capture coverage.

Remaining gates are the left-hand L1 route and held-only ring; convincing
manual-cartridge grip, exact loading-port clearance and broader manual recovery;
protected-target red weapon cross visibility;
retry/held-input recovery after the accepted death-screen visibility; broader
inventory permissions, other weapons and campaign mechanics. Full cylinder
loading, bow, scoped optics, dynamite, concentration, duels, climbing and horses
require their own native ownership and physical evidence. Ray's Bible use and
on-foot kick are accepted where exercised; this does not qualify concentration
or remove campaign-specific kick restrictions.

[VALIDATION.md](../VALIDATION.md#pc-mechanics-and-gameplay-hud-completeness)
owns acceptance; [ROADMAP.md](../ROADMAP.md#milestones-and-stabilization)
owns priority. Source/manual findings and host tests do not promote physical
gates. Local settings, extracted classes/manuals and run evidence belong under
ignored `work/`.

Authored VR status/wheel labels and inserted Sense gesture wording now select
English or Spanish from the exact game's startup `Game.ini` Locale assignment.
Native script declarations/comments do not select a language; missing, malformed,
ambiguous, oversized or unknown configuration falls back to English. This read
is bounded and read-only, with no native HUD update or gameplay eligibility query.
JNI strings remain UTF-16 copies; original dialogue/waypoints are never translated.
The renderer receives localized wheel cancel/confirm labels as neutral values.
Production and tests both compile UTF-8 source, preserving Spanish diacritics
rather than converting UTF-8 bytes through the Windows source code page.
Selection, Unicode preservation and cache invalidation are host-tested; locale
wording, accented glyphs and visor fit remain in the combined acceptance batch.

Scripted in-game movies have a separate native presentation owner: the shipped
`LawmanModuleSingle.IsAnyMoviePlaying` reads `m_cMoviePlaying`, otherwise both
owned `cBlack1/cBlack2` visibility flags. It has no update/factory side effects.
`LawmanModule.ShowMovieView` sets `bMovieView`; its subtitle route uses
`cSubtitleText` and movie create/destroy methods rather than the ordinary actor
`DialogSubtitle` reader. Movies may leave the timer running. The active adapter
now yields tracked stereo/body/gameplay ownership for this observation and
captures the whole naturally rendered native Present once for flat theater.
Its subtitle visibility/settings/fades remain native; no movie traversal or timer
is replayed for the second eye. Runtime/visor comfort and text fit remain pending.

The optional immersive cinematic route admits only a verified alive movie owner
with no frozen timer or mission-end UI and renders camera-only stereo. Native
movie `Sprite` exposes no text getter; the verified module/movie objects retain
no subtitle string for the ordinary actor text reader. The implemented immersive
route instead caches the exact module writer's normalized subtitle key/ID/movie,
then validates native ownership, visibility and settings before copying localized
text. That transport is host-tested; the operator confirms subtitle appearance
in exercised animations without specifying the rendering mode. Broader
mode-specific timing, clearance and recovery remain unqualified. Theater remains
the default route preserving the complete native subtitle pass.

Fresh native-stereo HUD composition can record bounded subtitle diagnostics with
the capture, pose, device generation, game text route and owner epoch. The
presenter records raster extent, placement, per-eye clip geometry and queued
draws. Offscreen geometry stays distinct from invalid optics, and a changed eye
outcome can trigger a record even for unchanged text. These are observations of
the mod panel and its source read. Native
subtitle pixels in the game's render target require separate evidence.
