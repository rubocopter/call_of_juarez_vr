# UI and input contracts

[Architecture](../ARCHITECTURE.md) · [Validation](../VALIDATION.md)

## Flat UI ownership

The active exact `LawmanModuleSingle` supplies `IsTimerFreezed`,
`IsMainPlayerAlive`, `IsMenuMissionEndVisible` (menu 38) and
`IsAnyMoviePlaying`. The last getter reads the playing movie or visible owned
black belts; it never starts/updates a movie. A stopped timer, dead player,
visible mission-end UI, scripted movie or unavailable observation yields native
stereo/body/gameplay ownership and captures native Present in flat theater.
A post-input check aborts the frame before body/eye writes if dispatch acquired
blocking UI. Death and movie ownership cannot be inferred from timer state alone.
Movies can run with a live timer, scripted camera and module subtitle sprite.
Yielding before stereo/body writes keeps the complete naturally rendered native
Present, including those subtitles, on the existing flat screen. The script moves
its image inside that screen; it does not drive the tracked viewpoint. End-of-movie
recovery retains the existing available-release barriers and scoped restoration.

The persisted VR cinematic preference can opt a verified live scripted movie
into camera-only native stereo. This route uses the natural scripted camera,
tracked head and the full wrapper for each eye, restoring camera state after
each pass. It cancels gameplay/reload/punch ownership and performs no tracked
body, hand or weapon writes. Invalid/dead/mission-end/frozen owners retain flat
theater; a frozen movie cannot safely be distinguished from pause by these
observations. Native visible black belts are also a positive movie-presentation
owner when `m_cMoviePlaying` is null. An exact current skippable sequence can
then own the camera-only route and subtitle cache. If both targets are absent,
the observation remains valid but retains theater to preserve the complete
native subtitle pass. No case grants gameplay. Native observation/read/lease failures
remain fail-closed. Transient capture pressure retains the last valid stereo image
within the existing 250 ms freshness window; admission alone does not extend
that window in passive movie/settings routes. A presentation owner or mode
change retires outstanding captures, and a newly queued fence cannot declare
the previous mode's displayed image current. Flat recovery waits for a newly
published complete pair. Sustained staleness falls back to native Present;
death, pause, ownership loss and failed native restoration invalidate immediately.
Immersive movies copy subtitles from the exact module's naturally scheduled
`OnShowSubtitle` writer. The hash-pinned archive transformation retains its
normalized key, ID, current movie and (only for the single-player subtype) its
current skippable sequence in transient fields. Wrong-ID hides preserve
newer lines; accepted hides clear the cache, and movie start/end/destruction clear
before original callbacks. Original native sprite/timing behavior stays intact.
The game-thread reader requires the same active module, movie or sequence, native/cache IDs,
visible subtitle parent and native subtitle setting. It localizes with `Text.Get`,
rechecks ownership and copies bounded UTF-16 directly into that captured pair.
A real movie takes precedence over a sequence. A cached movie line cannot be
reinterpreted as sequence text after its movie disappears, even with a reused
subtitle ID. The exact writer and shipped JVM verifier cover the additional
sequence cache; no native subtitle timer or sprite callback is replayed.
The immersive movie route has its own text cache. Theater preserves the
naturally rendered pass. For a local opt-in diagnostic, the presenter can
retain the lower half of both uploaded native eyes and the corresponding
composed crops from an accepted fresh submit. The observer matches a bounded
set of caption fingerprints against the same capture, pose and owner. Staging,
nonblocking readback and image export have independent lifetime bounds. The
observer does not change subtitle placement or native sprite visibility.

VR preferences are edited in native Options > Game. Post-.5 source removes
the held-Options quick editor, its OpenVR overlay, shared texture and redundant
cinematic writer. Options now forwards one fresh native pause press, with no
hold timer or release action. The versioned preference store, native OK/Cancel/
Defaults and saved cinematic/turning/weapon-guide choices remain authoritative.

The presenter retains a dedicated neutral-input release gate across startup,
focus/tracking/poll loss and native owner changes. Missing channels do not
fabricate releases of previously held controls; never-bound optional actions
do not block neutral input. `SettingsInputCaptured` now reports this availability
fence, not an open VR quick panel. It temporarily suppresses gameplay and native
pointer delivery until available buttons are released and sticks centered.

Immersive movies retain the natural-body camera-only route and block ordinary
gameplay/body/weapon mutation. Their proxy copies a separate fresh skip intent
before clearing UI/gameplay fields. Options/Circle/Cross and either trigger's
selection edge request the same native Escape consumer, with no repeated request
from the same tracking sequence. Pending edges carry their polled native owner
token; a gameplay edge cannot be combined with a newly observed movie owner.
The token also includes a bridge-owned movie epoch, established by JNI equality
against retained module/target references. The target is the current `Movie`,
or `m_CurrentSkipableMovieStart` only when no `Movie` exists. A known absence of
both retires the skip lease while preserving native black-belt presentation.
Replacing a target without changing
presentation flags invalidates the old input owner. Only that epoch leaves the
game adapter; no JNI reference crosses to the presenter. The two observation
references retire on movie exit/reset, with no native lifecycle mutation.
If an immersive capture temporarily falls back to natural theater output, its
controls retain this strict movie route instead of generic UI-back/pointer retries.
The game thread rechecks its active movie,
native `CanSkipMovie` and retained module/target identity before calling original
`OnInputKey(1,true,0)` and its release. Native restrictions, hint/loading and
mission-end ownership remain authoritative; no direct movie-end callback runs.
Scoped render-level restoration is required, and any attempted skip returns to
natural rendering rather than replaying the old camera snapshot into both eyes.
Refusal before entering native OnInputKey is distinct from an attempted native
key call, including a throwing call. A harmless refusal keeps camera-only stereo
only after reobserving the same admissible movie epoch; blocked or changed owners
retain natural fallback. Diagnostics distinguish native permission denial,
absence of a skippable sequence, bridge rejection and native-call failure.
Delivery does not prove a fade or skip completed. Theater keeps its existing route.

The natural-camera fallback has a renderer-only scope: its camera updater
forwards directly to the retained native updater without enabling/disabling the
relative pose tracker. A transient capture failure must not discard the VR base
or recenter hands on the next pose. Settings/camera capture backpressure may repeat
the last successfully queued pair within its ordinary freshness window without
renewing it. Failed native restoration invalidates it immediately.

The presenter intersects tracked `/pose/tip` with the flat screen automatically,
retains a valid hand owner and lets a fresh L2/R2 select that hand. No shoulder
activation is required. A valid tip missing the screen does not switch rays.
A hand/claim/click mailbox carries value-only coordinates to the game thread.

The presenter reuses bounded CPU scratch storage for flat-menu pointer uploads;
this changes allocation ownership only. It does not add native input authority
or establish a measured frame-pacing improvement.

The exact native sprite-tree dispatcher `0xC8F00` receives previous/new source
positions before the visual cursor is moved. `GetMousePos` observes native input
in X/Z, normalized to source X/Y; visual cursor echo is not proof of hover.
The global MainMenuModule UI is preferred for pause; an actually visible
`m_cYesNoDlg` is the modal root. Object existence alone is insufficient.
Passive discovery uses `FindUI`/existing fields rather than creating UI factories.

L2/R2 select through native input-context mouse press/release at `0xCC420`.
Cross retains global accept, Circle UI-back and Options pause. Back uses native
Escape routing, not `ShowPrevUI`. Intro/loading and pausing hints use their own
shipped consumers; HintManager belongs to GameMode through `LawmanModule.m_GameMode`.
Native input readback must agree within one pixel. Physical mouse activity has
priority for 1.5 seconds; observation continues while the VR beam is hidden.

Visible exact `MenuMissionEnd` (38) is a separate native input owner. Its static
text advertises Space to continue and Escape to quit; it has no Enter/mouse
consumer. A verified visible `LawmanModuleSingle` receives those press/release
events through its original `OnInputKey`, preserving its save/load/exit decisions.
Ordinary menus retain their existing UI consumers. Delivery alone does not prove
a retry or menu transition.

Queued clicks retain matching hand/claim/index identity through a confirming
Present. Failed delivery, owner/focus loss, navigation or UI-index change cancels
only the matching click. Held gameplay shoulders cannot cross into gameplay
until an available released sample. [Exact UI seams](../research/COJ_UI_MOUSE_PATH.md)
record binary contracts and rejected sprite-only/Windows-input alternatives.

Source-image width/height changes also cancel the pointer's click and hover
confirmation, while retaining automatic aim. A local geometry generation rejects
an in-flight old cursor result, including idle deliveries whose click ID is zero.
The first resized packet cannot enqueue a select edge; a subsequent deliberate
press needs fresh native hover confirmation. Mouse-priority policy is preserved.

Global OpenVR button edges require an available release after startup, action
loss or explicit invalidation. A failed/partial input poll clears all global
edges and partial output, even when earlier reads succeeded. Presenter focus,
dashboard and HMD tracking loss invalidate these edges and pending UI actions.
Stereo presentation state likewise discards partial eye confirmation across
tracking, connection and lifecycle loss; this is state policy, not a claim about
rendered image alignment or frame-pacing improvement.

## Shared preferences and native settings

`runtime/vr_settings` owns one synchronized preference store for cinematic mode,
smooth/snap turning, optional weapon guides and manual reload intent. The native Options > Game editor
reads versioned snapshots and submits values through that owner. An older
editor cannot overwrite a newer edit. Runtime reads use atomic publication;
native references remain on the game thread. Version 1 retains its cinematic
choice and supplies smooth turning; version 1/2 files default guides off.
Accepted saves write version 4; versions 1 through 3 retain install-default manual reload.
Missing/invalid files use theater/smooth/guides off;
unrecognized or unreadable startup files are preserved, with session-only changes
and explicit save-failure feedback. Atomic replacement preserves the previous
file when persistence fails. The held-Options presenter editor is retired.

The hash-pinned native editor extends the existing `MenuOptionsGame` class and
`OptionsGame.scr`, shared by main/pause Options, with four comfort and ten graphics
selectors plus save and Neural status labels. Graphics exposes enable, sharpness, contrast,
saturation, gamma, spatial edge smoothing, a requested reconstruction mode,
startup render scale, mounted peripheral comfort and a separate Neural request in English/Spanish. Native,
DLAA and DLSS Quality are selectable; the latter two explicitly report pending
qualification and retained native rendering. A saved request does not enable NGX
against unqualified game images. Numeric selectors
use five-percentage-point steps within each implemented filter's bounds; unchanged
rounded selectors preserve a more precise existing file value. Whole selector
rectangles use measured native layout and child click geometry; host nonoverlap
does not establish physical readability. It adds no UI index or class registry
slot. Original native
options, defaults, fonts, pointer processing and return behavior remain owned by
the game. Highlighting and Cancel do not apply VR choices. OK queues one request;
the bridge consumes it before publication/persistence and completes original OK
only after a successful save. Failed saves retain the visible page and distinguish
the session choice. A conflicting edit refreshes values and requires another OK.

Exact current UI type/visibility, native object identity and per-Show serial bind
the editor. Modal replacement and focus/input loss cancel its owner; reacquisition
clears an old request before synchronization. Ordinary native menu input stays
active; the presenter's neutral-input fence is separate from editor ownership.
Existing pause/gameplay release barriers still apply.
The four visible comfort preferences share `%LOCALAPPDATA%/CoJVR/CallOfJuarez/settings.ini`.
Version 4 adds `manual_reload` with
`install_default`, `off` and `on`. Versions 1 through 3 retain the install
default. The manual selector exposes Install default/Off/On and resets to Install
default under Defaults without publishing before OK. On is stored intent and
cannot bypass verified installed capability. Cinematic-only edits preserve the
other choices. Native labels
follow the game's startup locale (English/Spanish, English fallback), without a
separate VR language selector.
`runtime/graphics_settings` owns the ten graphics values in its separate strict
version-5 `graphics.ini`, accepting complete version-1 through version-4 files with the
missing choices defaulted to native reconstruction, automatic scale, no mask and Neural Off,
with a versioned editor store and coherent live
publication. The bridge validates all selections and both captured revisions
before editing either owner. Each file has atomic replacement; this is not a
cross-file transaction. A failure saving either file retains the visible menu,
session values and explicit retry feedback. Invalid/unreadable startup files
remain protected. The renderer takes one coherent published graphics tuple at a
fresh capture boundary through a short publication lock separate from disk I/O;
no per-frame file polling or re-filtering of repeated images is introduced.
Launcher resolution profiles retain their independent startup-only transaction.
Full LAA candidate preparation without an explicit resolution override reads the
saved menu scale through `cojvr_graphics_startup`: Auto/75%/100%/125%/150%/200%
query the current background OpenVR recommendation. Percentages multiply total
pixel count; each axis scales by its square root before rounding. The personal
2804x2860 menu entry is removed; explicit Manual CLI/launcher behavior remains.
V3 Manual index 4 migrates to Auto, rather than being reinterpreted as 150%.
Existing caps, unavailable-query fallback and profile restoration remain active.
This applies during the next preparation, not by resizing a running scene;
the public release launcher is a separate integration boundary.
Native selector usability and exercised holster assistance on/off have scoped
physical acceptance. Unreported comfort, persistence and interruption cases
remain separate gates in Validation.
See [UI research](../research/COJ_UI_MOUSE_PATH.md#native-vr-settings-integration-boundary).

## Expanded campaign input

The runtime exposes semantic actions; only the CoJ adapter maps native IDs.
Shaped analog actions 4–7 execute under the shipped controller-state lock,
then unlock/apply before digital one-shots. Native F/reload/jump/kick/equipment
reject locked calls and are not replayed by ApplyState. Partial delivery retains
per-action history and unsent edges without replaying successful commands.

The control mapper owns release-confirmed radial commands, Focus/manual crouch
toggles and held-button barriers. The wheel consumes right-stick/digital gameplay
input, retains existing movement/toggles and blocks snap until a centered sample.
Native permission remains final; denied sectors require center/another sector
before becoming eligible again. Unavailable actions never count as releases.

Fresh verified `IsRidingHorse` observation selects on-foot kick or mounted gallop;
unknown/changed owner requires release. F can mount synchronously, so mount/context
is rechecked before later shoulder/crouch/body/fire consumers. On-foot native
action 16 merges manual and physical crouch; persistent toggle action 17 is unused.
Mounted/unknown owners suppress synthetic crouch and its camera compensation.
They also suppress gaze-relative locomotion and automatic HMD actor-yaw commits.
Mounted forward/backward stays in the horse frame; lateral stick input remains
native reins and the right stick remains rider free look. The last committed
yaw reference stays shared by camera/hands while mounted or observation is
unavailable; recenter adopts the current native heading. A queued on-foot yaw
commit requires a fresh unmounted observation and the same player generation
after stereo restoration. Native horse/squint callbacks are not intercepted.
An opt-in mounted-motion observer reads the reciprocal rider/horse references,
native input requests, gait, turn rate and cached physics velocities after input
dispatch and before the next simulation update. It retains local references for
one call, brackets value/identity reads and verifies the bridge generation before
publication. `movementTraceEnabled` admits at most one attempt per 100ms and 2048
attempts per enabled interval; failed reads consume the budget. No controller,
simulation callback or global horse reference is retained. Cached values do not
prove immediate input response, physical displacement or rider-camera comfort.
Create hold recenters once at 800 ms; a short released tap requests Objectives.
[The controls document](../research/COJ_PC_CONTROLS_AND_HUD.md#default-sense-controls)
owns the sole default layout and exact action mappings.

Prepared duels have a separate exact native input owner. The adapter verifies
the local player's module, duel participant and native action identity, then
forwards right-stick axes through the original mouse-axis consumer with shipped
pad shaping and instance gains. The empty-hand downward gesture additionally
requests one native minimum draw displacement using current native real delta
and sensitivity conversion; default pad gain alone cannot draw at typical VR
update rates. No native threshold, clock or equip state is modified.
The VR entry additionally requires a fresh tracked right-hand aim tip: point
at least 45 degrees down and center the stick before pulling down to draw.
After an admitted draw, a positive stick cannot raise the native gun until the
physical tip returns above -30 degrees. These are gesture UX thresholds, not a
measured holster or body socket. Pre-aiming plus stick-only draw/raise is rejected.
Pose/input/owner loss, stale or reversed samples and recenter require a fresh
lowered/centered baseline. Correct physical draw/raise and rejection of exercised
incorrect postures have scoped operator acceptance; broader timing/retry remains
separate in Validation.
Native draw/raise/timing and trigger permissions
remain final. A fresh centered sample is required on ownership/input loss and
each native game clock receives at most one delivery, even if VR renders faster.
Ordinary smooth turn and body-follow yaw yield to this owner, because the same
native RotateHorizontally method becomes duel aim. Actor-yaw commits recheck
ownership after callbacks before a nonzero write. The concentration scene is
independent; no concentration or weapon-equipping logic is replaced.

Weapon reticles retain two independent hand slots, each with a complete pair
of captured-eye projections. Every currently verified muzzle is displayed,
independent of trigger state or last shot; a missing/reloading weapon cannot
borrow the other hand's ray. The right procedural whip retains its existing
admitted ray. Native no-shoot warnings are assessed separately for each hand,
and frame identity, native gameplay ownership and stereo restoration still
gate publication. The operator confirms the combined candidate's exercised
dual-reticle presentation; precise ballistic agreement, protected-target warning
appearance and broader recovery remain separate gates.

Optional wheel haptics describe fresh highlighting, not command success: right
hand, 12 ms, amplitude 0.18, 120 Hz, minimum 80 ms cadence and maximum 100 ms capture
age. Initial/reacquired/context/resource baselines are silent; stale/centered
captures and output failures never queue/retry. Per-hand output faults are isolated.

`runtime/body_haptics` is a separate, host-tested admission foundation for optional
body feedback. Value-only session/owner/input/availability epochs, monotonic
event sequences and injected time provide silent acquisition, 100 ms freshness
and consume-before-delivery behavior. The only pattern is a QA vest-test intent;
recording/fault sinks exercise it without any SDK, device or gameplay producer.
Commands are for immediate consumption; an asynchronous provider must add its
own bounded freshness and lifecycle contract. This policy owns no OpenVR hand
output, SDK loader, worker, vest model or physical-support state.

## Equipment wheel and wrist compass

Basic virtual holsters reuse the existing native equipment toggles through
`CoJVirtualHolsterState`: left hip/Action grip selects the left pistol, right
hip/Kick grip the right pistol, right shoulder/Kick grip the long weapon, and
left shoulder/Action grip the bow.
These are ergonomic tracking-metre gesture zones relative to the HMD position
and horizontal heading, independent of native body sockets or visible holstered
meshes. Looking down does not pitch the zones. Earlier exercised holsters/guides
and assistance on/off retain scoped acceptance; broader fit/recovery remains open.
Current hip zones use 11 cm radii and shoulder zones retain 24 cm; visual half-extents
share those actual interaction radii. Thin antialiased 128x128 rings retain clear
centres and carry small pistol, long-gun or bow marks below the centre. The
available color requires the same hand to be armed for a fresh grip edge. The
fore-end guide draws a thin L1 bracket at the existing acquisition point.
A positively observed native world selection preserves fresh
left-grip Action near the hips over holster intent; ordinary front selection does
not block a valid behind-shoulder gesture. Native nearby-weapon/ready guards
remain authoritative. Prior consumed holds still require release.
These refinements have host gesture/pixel coverage and require physical checking.
The exact adapter requires ordinary on-foot gameplay, known non-duel ownership,
stable idle/empty native hand tuples, no carry/death/reload or nearby world
weapon, no manual reload or
active bow draw, and current native slot ownership/permission. It issues one
existing selection edge; native toggle/equip/hide and animation remain authoritative.
Conflicting wheel/fire/equipment input rejects. A captured grip suppresses its
Action/Kick/Gallop meaning and shoulder availability through physical release,
including zone exit and context/tracking loss. Missing or unavailable input is
not a release; failed selection is never queued for a later owner. An unclaimed
other-hand Action/Kick cancels selection, and an admitted slot edge cancels any
older pending shoulder pulse before native delivery. Precise socket
contact, model attachment and duel drawing remain separate contracts.

A known zone press is reserved before conflict/freshness/arming admission, so a
blocked holster attempt cannot fall through to a kick or Action, including after
leaving the zone while held. Selection retains all original readiness checks.
During a manual reload session the zone observer still consumes such grips but
has no native selection readiness. Ammunition pickup/carry/release uses the free
trigger (L2/R2), whereas holsters use grip (L1/R1); an empty support hand and an
admitted weapon remain necessary. No model/socket attachment is inferred from
either gesture. Guides report conflicting trigger/reload/wheel input as unavailable.

The native comfort option enables colored holster guides, off by default. The
adapter uses the same canonical centers/radii as grip admission and captures
head-relative billboard corners with the gameplay pair. Available, hovered and
unavailable states have distinct colors. The renderer uses bounded immutable
translucent textures; invalid projection hides a zone in both eyes, and optional
guide failures preserve essential HUD text. Blocking UI and wheel ownership hide
the guides. These hints have no scene depth or native contact authority.

Post-.5 development adds a separate ammunition pickup marker to that same
default-off preference. The reload gesture publishes its exact source and
shared pickup predicate, including the fresh-trigger-release barrier; guide
presentation cannot grant a cartridge or native reload request. Only a supervised,
admitted manual waiting phase with positive native reserve advertises pickup.
A small cartridge icon distinguishes ammunition from grip-based holsters:
gold locates the source, green marks a nearby released hand and grey requests
trigger release. Carry/replenishment, closing, cancellation, context/tracking loss
and invalid geometry hide it. Manual sessions hide holster rings while their
hands are owned, preserving the existing grip-consumption policy. The captured
source is transformed into that frame's head space; no anatomical pouch is inferred.
Queued ammunition markers additionally require the current reload-owner epoch
at composition, valid projection in both eyes and the current guide preference.
Distinct immutable textures remain optional and preserve essential HUD on failure.
This has host coverage only; visual fit/readability remain in Validation.

The wheel uses procedural leather, brass, stitching and amber highlights while
preserving native localized labels, sector order, permissions and input policy.
Its styling has host raster coverage only; visor readability remains unqualified.

Read-only game-thread readers copy native inventory permissions, actual rotor
IDs, visible waypoint/map orientation and owned HUD caches into bounded neutral
snapshots. No eligibility factory, timer, HUD or gameplay update is invoked.
JNI references never cross threads. The compass follows the captured left grip
and native guidance; invalid pose, back-facing geometry and blocking UI hide it.

The presenter caches transparent wheel/compass rasters and a separate wrist
status card. Native health/ammunition have priority within ten copied rows;
optional countdown, horse, concentration and posture/shadow rows fail independently.
The visible owned health row optionally supplies a bounded 0–100 percentage
parsed from its native numeric cache. Its wrist meter and low-health text colors
are presentation only; missing/out-of-range metadata preserves ordinary text.
Only that row changes, with no new health reads, gameplay calls or authority.
Optional rows also carry bounded renderer-neutral decorations from the same
admitted caches: paired percentages with warning direction and a discrete state
badge. The CoJ adapter maps horse health/fatigue to separate half-row meters and
committed concentration mode to ready/active/cooldown/unavailable. Fatigue fills
up as native tiredness increases; no remaining-stamina conversion or cooldown
progress clock is introduced. Decorations follow actual appended rows and cannot
displace essential rows. Missing/invalid/overlapping meter metadata retains text;
the existing health meter has priority. Context/tracking loss clears the whole
captured status, and unchanged content reuses pixels. These semantic graphics
are host-tested; they do not capture native HUD sprites or establish visor fit.
Fatigue is not remaining stamina; shadow does not guarantee enemy invisibility.
Pixel rebuilds and bounded game-owner observation run at up to 10 Hz while each
captured frame retains its own geometry, optics and resource identity.

Ordinary Focus reads cached squint factor/maximum and applies
`1 + (maximum - 1) * factor` to copied asymmetric render-eye tangents. The copied
scene-eye baseline is divided by magnification about its existing binocular
centre; otherwise narrowed FOV multiplies displayed disparity. Physical runtime
IPD/tracking, eye cant, UI optics and restore preimages remain unchanged. It never calls CalculateZoom via
GetBeingZoom. Bow concentration combines squint with the existing module
`BulletTime` current/target caches using the original clamped proportional rule
and `squint + concentration - squint * concentration`. Actual/desired bow
identities and module/BulletTime ownership must remain stable; no native update
or parameter factory is called. Invalid caches/context fall back to physical
optics. The exact scoped Winchester additionally reads the already-existing
module TreeMap parameter and cached default-camera FOV, bracketing parameter,
camera, module, state and weapon identities. Its native scope-visibility predicate
and camera-normalized magnification govern a binocular scene-scope fallback;
no parameter factory or native camera/zoom update executes. While native scope
visibility is active, a virtual scene yaw/pitch follows the verified rifle ray in
the compensated tracking reference. HMD orientation remains validated and is
submitted physically to the compositor, but does not steer the scope image.
This angular policy also suspends HMD-driven actor/upper-body yaw and
gaze-relative movement while the exact cached native scope owner is visible.
The last actor-owned yaw remains the camera/hand reference. A fresh post-input
scope observation prevents a queued actor turn on the frame that Focus enters;
scope exit resumes ordinary body following. Recenter and player-generation
invalidation retain their existing reset boundaries. Native scoped camera yaw
need not follow a written actor yaw one-to-one, so replacing only the final
render quaternion is insufficient to isolate the controller's upstream ray.
Head translation retains its existing mapping. Scope pose and eye frusta commit
together; failure or scope exit restores ordinary head-driven view. One
binocular-centre angular shift aims both parallel frusta toward the verified
muzzle ray's existing reticle reference plane in that scene orientation.
Each original asymmetric principal point is preserved; independent UV=.5
convergence is rejected because it changes the displayed binocular alignment.
Normal camera transactions restore shifted frusta/scene offsets. Losing
verified ownership uses physical optics. The complete current right-reticle pair
authorizes per-eye lens centres/radii projected from one shared angular aperture,
with black exterior and a thin post-filter sniper rim/cross, even
when optional colour processing is off; stale/partial pairs cannot activate it.
The original FPPCamera mask update is suppressed only for the locally tracked
stable exact rifle; ordinary updates retain its complete native object lifecycle.
This is a scene-scope fallback, not a telescope texture. Validation owns scoped
acceptance and the head-input defect; the controller-only orientation correction
alone failed physical head-yaw isolation. The subsequent body-yaw policy has
host regression coverage only, independently of bow cache acceptance.
The admitted current native protected-target flag colors the scope sight red
after scene filtering; it cannot be discarded by suppressing the old reticle.

## Essential gameplay text

Bounded readers preserve owned native visibility/alpha, localized hint/interaction
text and subtitle settings/dialogue ownership. UTF-16 snapshots travel with exact
capture identity and eye optics. The D3D11 presenter caches finite-depth Unicode
panels after copying fresh world content; empty snapshots remove old panels.

Authored VR wrist labels, equipment sectors/confirmation and controller-gesture
wording follow the startup `Game.ini` `Locale("En")`/`Locale("Es")` setting.
The game adapter reads the bounded configuration once on exact-build installation;
missing, unknown or ambiguous settings use English. Native copied dialogue,
notices and waypoint text remain unchanged UTF-16. Renderers receive copied
labels, including wheel confirmation text, without game-language parsing.
Production and host targets compile UTF-8 sources consistently; test-only UTF-8
previously masked corrupted authored accents in the production DLL.

Copied prompts translate only explicitly delimited default campaign keys and
observed aliases. Native strings/dialogue/bare letters and digits remain unchanged;
custom PC keybindings and unobserved locale names remain ambiguous. Post-.5 source
can replace mapped gestures with the connected OpenVR origin's hand/component
name. The input owner copies bounded UTF-8 names into owned UTF-16 snapshots;
missing or multiple distinct origins use localized semantic action names rather
than an arbitrary controller. Hold/tap and wheel direction/release remain explicit.
Without a runtime metadata source, the existing Sense presentation is preserved.
An invalidated source retains a nonzero epoch with empty labels and uses semantic
fallback until fresh metadata arrives; it cannot create an unfenced Sense label.
This does not describe arbitrary binding chords. Optional graphical glyphs require
one qualified connected origin and an exact inspected controller/component/input
tuple; unknown devices, chords and ambiguous sources retain the text fallback.
Glyph metadata has a separate bounded lifetime and binding epoch.

Origin metadata is cached until binding/device/input invalidation; empty or failed
lookups retry at most once per second without querying settled actions again.
Optional name errors cannot fail an input poll.
Routine focus/settings edge resets retire the presentation epoch without
requerying settled binding metadata every frame; failed polls and actual
binding/device changes also invalidate the source cache.
Invalidation clears published names, and publication rechecks generation under
the event lock. Generations remain distinct across runtime replacements within
the process. Captured translated text carries its binding generation; the
compositor hides stale control hints while preserving native subtitles. No native
string, input binding or gameplay permission is changed. Text/status recovery is
separate from graphical native HUD capture.
Generated reload and duel coaching fits both captured eye projections on a
common plane at subtitle depth. A fixed lower edge keeps changes in text
length from shifting the panel's baseline. Reload coaching follows the
active weapon route and the game's English or Spanish locale.

The ordinary OpenVR route keeps native desktop pixels at Present for monitor
viewing and screenshots. VR capture and luma diagnostics run before the
original Present. The retired blackout rendered the same frame, then added a
GPU save, clear and restore around Present without a measured performance gain.
`LatestTracking` drains pending pause, UI, recenter and objectives edges and
belongs to the input consumer.

Native hint, mission-notice and timer panels share a reading anchor captured when
their visible interval starts. Hint/notice changes or game-owner changes acquire
a new anchor; timer ticks retain it. Their complete stack fits both captured eye
projections, including a hint without a timer. Composition transforms the anchor
through the producing frame's HMD pose rather than the latest runtime pose.
Recenter, flat presentation and device-generation changes retire the anchor.
Subtitles, interaction coaching and tracked hand/wrist surfaces retain their own
placement policy. Flat menus remain world anchored; a changed main-menu reference
acquires its new anchor only when the corresponding frame upload commits.
These are presentation and input-ownership contracts, not physical fit acceptance.

The same default-off weapon-guide preference also enables short localized manual
reload instructions. They follow the supervised session's pickup/release/carry/
insertion/continuation state and correct support-hand action, never infer ammo or
grant an insertion. Native hint/interaction text takes priority. Each stage lasts
at most three seconds; stale samples, changed player/weapon/input/binding identity,
closing or invalid tracking hide it. Queued instructions additionally require the
current reload-owner epoch, unexpired deadline and enabled guide preference at
composition. Text deadlines share the presenter's GetTickCount64 clock; the
independent high-resolution gesture clock never authors presentation deadlines.
The presenter also retires expired controlled text before repeated
eye submissions: at most four small renderer-owned background rectangles preserve
the world and other HUD underneath. Their total backing is capped at 16 MiB,
reused by extent/format and released on reset; whole-eye preimages are excluded.
Controlled text is drawn last, after both eye backups are prepared; unavailable
backup suppresses that controlled text rather than painting an unretirable label.
Device/context/target mismatches discard identity without restoring elsewhere.
Optional button-art expiry alone restores those controlled layers and redraws
their still-current semantic text, using one owned capture for the original
layout. Other HUD is not drawn twice. The refresh cannot extend the instruction
deadline or survive binding, owner, guide-preference or device/target invalidation.
This prevents an expired icon from blanking a valid sentence until a fresh world
frame; physical stability remains a separate gate.
A new successful world upload discards the previous preimage, while a rejected
no-write upload keeps its retirement fence. Fixed-output writes retain frame
authority. Physical readability, resource pressure and gesture fit remain separate
validation gates.

Critical alerts have independent captured head-space presentation: the visible
owned countdown title/exclusive number and objective/journal notices do not
depend on wrist tracking, orientation or ten-row status capacity. Read-only
HUDManager slots 12–17 supply naturally localized text and active threat caches;
each domain clears independently on hidden/foreign/invalid owners. The native
timer and fade clocks remain authoritative. Native absolute threat bearings are
resolved against CoJ's camera-back convention into viewer-to-source directions,
converted through the captured tracking basis and HMD orientation, then composed
as green direction/red damage chevrons with observed native alpha. Immutable
glyph textures are reused across bearing/fade changes. Full per-eye projection
and capture identity apply; invalid second-eye projection suppresses both eyes.
This semantic recovery is host-tested and has scoped operator headset acceptance
for the recovered countdown, encountered notices and corrected attack directions.
Broader campaign/owner-loss coverage remains separate; it does not establish
native sprite capture or complete HUD coverage.
