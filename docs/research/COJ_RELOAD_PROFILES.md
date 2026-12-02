# Exact reload profiles and authored animation

[Research overview](COJ_RELOAD_OWNERSHIP.md) · [Research index](../README.md#exact-game-research) · [Validation](../VALIDATION.md)

Exact-game research for the reference Steam Call of Juarez (2006) build. The [reference archive and scope](COJ_RELOAD_OWNERSHIP.md#current-regression-boundary) apply to these findings. Earlier candidate observations retain their recorded scope.

## Exact revolver profiles

Current passive admission uses an exact concrete-class table, not a pistol base
class or model-name prefix. Native single-round manual sessions now include
`WeaponPistolPeacemaker`, `WeaponPistolFrontier1878_Regular`,
`WeaponPistolFrontier`, `WeaponPistolWalker` and `WeaponPistolCogswell`.
The latter three are implemented/host-tested extensions; scoped Peacemaker
acceptance does not qualify their appearance or campaign recovery.

The shipped Frontier/Walker/Cogswell logic constructors select non-whole-clip
reload and the ordinary pistol state machine. Their primary ammunition parameter
classes are respectively `WpnAmmoPistolFrontier`, `WpnAmmoPistolWalker` and
`WpnAmmoRifleCogswell`. Observation copies `PawnInventory.nAmmoPistol` for the
pistol-ammunition profiles and `nAmmoRifle` for Cogswell. Native parameters,
capacity and reserve remain authoritative at request/insertion: whole-clip,
multiple ammo types and network contexts reject the manual path.

Current manual-option source additionally integrates Winchester/Scope/Henry/Volcanic,
selected-index Remington/SawOff/Derringer/Lemant and whole-clip Schofield base/A/B;
the production composition is described below. Legacy `_Old` classes and unknown
subclasses have no manual admission. Published .5 behavior remains narrower.
`WeaponHenry1863` is an exact original alias whose sole constructor calls
`WeaponRifleWinchester.<init>()`; it has no declared logic/ammunition override.
Current source admits only that pinned alias to the inherited 12-round,
right-owned, rifle-reserve body21 unit route. Native capacity/type/owner and
archive identity remain checked. Host fixtures exercise ten successive cycles,
reserve accounting, wrong hand/type/capacity and callback faults. Campaign use,
physical playback and a qualified model/guide route remain unproven.
Square retains its native fallback in positively identified unsupported contexts.
For the exact base `WeaponPistolSchofield`, live observations identified a
native reload after Square during the fire tail with ammunition still loaded.
The armed hand reported `32,1,1,1` in current/destiny/desired/actual order and
the opposite hand was empty and at zero. After two consistent class, slot,
state, owner and ID observations, the adapter can hold the press for up to
450 ms. Dispatch still requires the same player, weapon and hand to pass the
ordinary manual idle admission. A new armed trigger or loss of the owning
context clears the press. This routing change has host coverage and bounded
live evidence of deferred base-Schofield presses reaching idle manual opening
and native clip transfer. The operator reports improved loading with the
18 cm insertion zone. Broader interrupted requests retain their physical gate.
Three later native dispatches also observed `31,1,1,1` on the armed Schofield
and a zero support tuple. The original state router maps 31 to `Attack` and
32 to `AttackEnd`. The same bounded deferred request now covers the exact
31-to-normal-idle tuple for base/A/B. Stable alternate idle `129,129,129,129`
has the native alternate flag. A finished visor trace records nine solo native
reload dispatches in that bank while manual reload was enabled. The adapter now
withholds native reload for exact base/A/B in manual mode. Alternate-fire idle
still uses its authored handling when the preference is Off.

The pinned original `WeaponFire.AttackInside(ZIZ)V` debits the selected ammo slot
through `SetAmmoCount(II)V` at offset 190. The Schofield candidate observes this
particular confirmed slot-zero debit and stores the number of cases on the
exact weapon object. `WeaponFireAmmo.SetAmmoCount` resets the transient count
when its native backing storage changes, and the shot wrapper reinstates the
incremented count after its verified write. Shots fired before this runtime
have no case history. The native weapon supplies aggregate counts and measured
drum poses. A retained 21-state ticket governs case ejection and bundle loading,
including the selected hand of an exact pair.
The ordinary right-owned `WeaponRifleWinchester` with empty support showed
the same `32,1,1,1` tuple during the authored 0.6-second fire tail. Square
then reached action 31 and the original body cycle refilled two or three
chambers with matching rifle-reserve debits. Source uses the same
450 ms deferral and fresh idle admission for that exact rifle. The scoped
Winchester and other long guns retain their previous routes. Host fixtures
cover this distinction and the ordinary Winchester manual handoff.
One later exercised session records an exact Derringer and support-occupied
contexts, with no admitted manual session or insertion. The operator's report
of conventional reload in that session does not qualify new cartridge visuals
or invalidate earlier admitted-revolver acceptance; other unclassified pistols
cannot be identified from that trace. Free-trigger L2/R2 ammunition pickup is
distinct from grip L1/R1 holstering. The holder-zero Remington support correction
does not admit any new weapon to manual reload.
New profiles do not acquire measured loading-mouth geometry, a port writer,
ejection, chamber occupancy or an exact-calibre cartridge model. The existing
grip-zone presentation/gesture and scoped thumb feedback are reused only after
native-confirmed unit loading.
Current native reserve must be positive before the persistent session offers or
carries a cartridge. Reserve loss withdraws presentation and any continuation
token; native waiting/close supervision and the original physical trigger claim
remain active. A replenished native reserve does not authorize a held trigger:
fresh release is still required. This consumes existing exact-profile readback,
with no reserve replica, transfer, refund or automatic close added by VR.
If native waiting continues at zero reserve, optional coaching explains how to
close with the current reload action label. The existing three-second lifetime,
guide opt-in, owner/binding checks and native-text priority remain authoritative.
Negative/invalid readback cannot present that instruction.
The bridge brackets native heartbeat/insertion helper lookup and execution with
the same player and generation. It exposes success only after draining/checking
JNI exceptions; a stale owner or success followed by an exception produces no
accepted insertion. Fault injection qualifies host behavior only.

### Additional families: original-archive reload contracts

Read-only inspection of the pinned original `code.pak` (2026-10-21) establishes
the following exact constructor and ammunition boundaries. These are **static
findings**, not headset acceptance or permission to enable manual loading.
`PawnArmed.WeaponReload(LWeapon;)Z` searches ammo indices in ascending order.
Non-whole-clip weapons receive at most **one unit total**, exiting after the
first successful index; whole-clip weapons continue through all indices and
receive up to the remaining capacity **per index**. The decisive exit is at
bytecode offsets 148–152, after the loaded/reserve writes. Thus one whole-clip
call is not necessarily one physical cartridge, and a non-whole-clip call
does not expose caller-selected index ownership.

| Exact weapon | Native contract | Remaining physical qualification |
| --- | --- | --- |
| `WeaponRifleWinchester` | Whole-clip **false**; index 0 `WpnAmmoRifleWinchester`, 12 rounds from rifle reserve; authored reload begin/loop/end. | Native cycle playback, support release/regrip, loading port and live count/readback. |
| `WeaponRifleWinchesterScope` | Inherits Winchester's per-round logic; own `WpnAmmoRifleWinchesterScope` index 0. | Separate exact class and optics/hand ownership. Scoped grip/fire have exercised acceptance; current source shares the exact native-cycle manual route with ordinary Winchester, pending physical qualification. |
| `WeaponRifleRemington` | Whole-clip **true**, `WeaponRifleDoubleAmmo` storage; indices 0/1 both use `WpnAmmoShotgunRemington`, capacity 1 per barrel (shotgun reserve). | Per-shell port, gesture, callback/animation playback and live selected-index readback. |
| `WeaponRifleRemingtonSawOff` | Inherits Remington's two ammo indices and slot storage; own logic sets whole-clip **true**, with single-hand/other-hand flags. The VR manual route requires the other weapon slot to be empty. A live dual-equipped attempt instead routed Square to native reload with Manual Reload enabled. | Per-shell playback with free support, either-hand ownership/fit and recovery. |
| `WeaponPistolVolcanic` | Whole-clip **false**; index 0 `WpnAmmoPistolVolcanic`, capacity 8 (pistol reserve). | Native cycle, loading mechanism/port, pose, hand interaction and ammunition appearance. |
| `WeaponPistolDerringer` | Whole-clip **true**, `WeaponPistolDoubleAmmo`; indices 0/1 use `WpnAmmoPistolDerringer`, capacity 1 each. | Per-chamber port, loading/ejection presentation, native playback and recovery. |
| `WeaponPistolLemant` | Exact archive spelling is **Lemant**; whole-clip **false**; rifle index 0 (capacity 1), pistol index 1 (capacity 8). Original transfer stops after the first successful index, preferring 0. | Live index/reserve readback, explicit mode/port ownership and distinct ammunition presentation. |
| `WeaponPistolSchofield` / `_A` / `_B` | Whole-clip **true**, capacity 6 (pistol reserve). | Bundle gesture, live full-clip readback, native close, model contact and recovery. |

The double-ammo classes store slot 1 in `m_iAmmo1Count`; observing only
`GetAmmoCount(0)` misses its occupancy. The legacy paced route and isolated wait
experiment retain one-index/non-whole-clip admission. The production manual
variant instead validates each exact class's original whole-clip flag and
ammo-type count, then selects its distinct transaction; mixed families never
share a scalar count or a whole-clip default.

### Legacy firearm scope

Exact class-name scans of the installed original maps, scripts and class
references found modern campaign firearms in serialized map entries. Among the
legacy profiles, the concrete spawn reference is `WeaponRifleShotgun` in
`LawmanTestFXModule`. Campaign reach for the six legacy classes remains
unqualified. Old Henry's `WeaponBullet` storage holds 13, while modern Henry's
rifle reserve route holds 12. The old pistols also use legacy `WeaponBullet`
storage. The legacy nine-round pump uses `TPPshotgun.3DA`. The presence of these
classes and meshes gives them separate native accounting and geometry gates.

### Production manual family composition

Base Schofield whole-clip loading has exercised functional operator acceptance
and correlated count/reserve readback; appearance and intermittent retries are
not accepted. That evidence does not qualify A/B or other families. Source now
consumes the empty-trigger opening hold until a fresh available release before
allowing armed-trigger closure, preventing that same opening press from closing
the session on its next frame. Other failed carries remain unattributed without
release-pose/continuity evidence; a zero rejected-native-call count is not a
zero failed-gesture count.

`patch_manual_classes` now emits one combined, original-hash-pinned player and
one state machine for the manual option. Five admitted revolvers retain native
unit insertion. Exact Winchester, scoped Winchester and Henry 1863 use the
12-round rifle reserve profile. Volcanic uses the eight-round pistol profile.
All four call the original `PawnArmed.WeaponReload` once per accepted insertion.
The body21 cycle checks the exact object around callbacks, preserves the retained
completion veto until retirement and requires another completed body wait.

Remington/SawOff and Derringer (1+1), and Lemant (1 rifle+8 pistol), use
`cojvrInsertManualIndexedRound(I)Z` with a C++-captured pickup index. The original
indexed loaded/reserve setters perform a new selected-unit composite; this is
not the original ascending/whole-clip authority. Both loaded counts, all typed
reserve counters/maxima, retained ticket/hand/machine and native callback effects
must match before success. Shared reserves are counted once. The lowest eligible
index is chosen for each fresh pickup; a carried release never changes index or
reserve type because another slot becomes eligible. No explicit barrel/LeMat
mode selector or physical loading-mouth alignment has been qualified.

Production indexed insertion now composes the guarded body21 replay after its
selected-unit/event readbacks when another native unit remains. The native
Started callback retains zero-unit `Reload(index,0)` over both indices. Complete
typed vectors, retained ticket/body/hand/machine, counter objects/maxima and
callback effects are rechecked; only its scoped self-Clear skips termination.
Body identity is checked after virtual readers and before replay or close;
another object with the same state ID cannot inherit the transaction. If a
callback substitutes body21 on the retained hand/machine, a separate field-only
completion lease withholds that object's ammunition authority through natural
retirement, including probe loss and exceptions. It never forces a replacement
body to close or replaces the original Throwable. Ordinary reload recovers after
the retained bodies retire.
Readiness changes to Status1 until the next natural body wait returns Status2;
full/exhausted weapons instead close natively. C++ exact indexed profiles and
typed readback feedback recognize that Status1 only with matching cycle flags,
while clip remains a closing-only route. The gesture withdraws presentation
during replay and requires a fresh available release/pickup after waiting.
The evidence analyzer reports this exact typed cycle readback without granting
physical acceptance. Combined interpreted/native-host fixtures and shipped JVM
verification qualify source behavior only; actual mechanical playback and
per-model recovery remain unqualified.

Schofield base/A/B retain original whole-clip semantics. One deliberate insertion
calls the original authority for `min(6-loaded,reserve)` rounds, proves the delta
and native event, then closes on the retained machine and verifies after native
close callbacks. Its provisional bundle contains the expected number of imported
textured cartridges, replacing the older 16-surface proxy in the production manual
clip path. One mesh plus up to six captured instance offsets preserve original
UVs/normals; bounded renderer chunks stay below the D3D11 constant-buffer limit
and use deterministic global face ordering. Single imported-mesh proximity
metrics are not reported as bundle contact. This is not a measured clip/speedloader
model or exact Schofield calibre. Cartridge calibre and shell fidelity
for other profiles remain provisional. All paths share the original native
20/21/22 scheduler, zero-transfer close, watchdog and exact-build rejection.

Shared busy/fault guards exclude entry through any family during another
transaction, including parameter/event/Clear/Set callbacks. Partial effects or
exceptions quarantine without retry/refund; Java local references and callback-
free retained-field proofs remain authoritative inside each call. C++ vectors
are copied observations/feedback only, not invented cross-poll Java leases.
Before the first virtual validation callback, each production insertion route
and waiting heartbeat retains a field-proven body/hand/machine lease, including
the heartbeat before any cartridge is picked up. Loss of the mutable probe or a
thrown callback cannot release its zero-transfer fence. The pending original
completion still performs native movement/end bookkeeping but skips ammunition
authority, including when the actual weapon changes. Native body retirement
releases the lease so a later ordinary reload can transfer normally. Transient
busy/self-Clear scopes clear on exceptional exits; the original Throwable and
ambiguous-result quarantine survive without compensation.
Ordinary native/non-manual variants retain their separate behavior. These source
extensions still require live/headset playback, support release/regrip, loading
geometry, presentation and recovery qualification before support claims.

### Indexed transfer boundary — static only

The pinned original `PawnArmed.WeaponReload(LWeapon;)Z` is 163 bytecode bytes.
After success, offset 148 loads the whole-clip flag; `149: ifne 155` advances
the index only for whole-clip reload, whereas `152: goto 161` returns for
non-whole-clip reload. Missing counter, full slot and empty reserve skip to
155 without success. Lemant therefore loads rifle index 0 first if eligible;
otherwise it can load pistol index 1. It does not debit both pools in one
ordinary non-whole-clip invocation. This control flow supersedes the earlier
per-index non-whole-clip interpretation.

`PawnArmed.WeaponReload(I)Z` indexes `ActiveWeapon` and delegates to the weapon
overload: its integer selects a **hand**, not an ammunition index. The examined
exact weapon inheritance chains have no indexed reserve-aware reload override.
`Weapon.Reload(index,amount)` / `ReloadInside` can change the chosen loaded
count, but play body audio first and never debit reserve. `ReloadForce` also
omits reserve; `ArmedPlayerBeing.ForceReloadWeapon` iterates all indices and
does not cap its requested count by the available reserve. None is a proven
indexed one-unit inventory transaction or an audio-only substitute.

Both double-ammo setters clamp/store only slot 1 at offset 26 when index is 1,
then delegate to their parent at 32. Slot 0 reaches
`WeaponFireAmmo.SetAmmoCount` (store at 25); the other slot is not also written.
Both paths ultimately call `Weapon.UpdateAmmoSkin` and native `SetSkin`.
These indexed setters are real storage primitives, not reserve transactions
or proof of event-free native skin/mechanical behavior.

Restricted original transfers are statically predictable without changing
parameters: Remington/SawOff/Derringer load one selected empty slot if the other
slot is full and matching reserve is available. With both empty and one shared
reserve unit, they load index 0 only; with at least two, they can load both.
Lemant can load index 1 only when index 0 is not eligible. These are preconditions
for future observation, not manual admission or a general index-selection API.

Any future one-unit proof must retain the same player, actual/active/desired
weapon object, armed hand, context and native owner on both sides, plus both
loaded counts and every involved reserve pool. Require selected count +1,
other count unchanged, selected typed reserve -1 and other distinct pools
unchanged. Remington shares shotgun reserve across its two indices; Derringer
shares pistol reserve; Lemant has separate rifle/pistol pools. Count a shared
pool once. The current ammo0/single-reserve observer and pistol/rifle-only
feedback predicate cannot qualify these transactions.

The original method returns true without transfer for a non-owner at 13–14,
does not itself verify `weapon.cOwner == caller`, and writes loaded count
before reserve (130, 143). A Boolean is insufficient; an exception can leave a
partial write. Never retry/refund or temporarily fill another slot, alter
reserve, change whole-clip policy or replay a completion callback to force
selection. Post-.5 source now implements a separate read-only two-index,
typed-reserve observer of ordinary native reload; arbitrary indexed transfer,
native skin side effects and physical opening/port ownership remain unproven.

The observer admits only exact Remington/SawOff/Derringer/Lemant classes, holds
one-poll JNI locals and checks every nonempty active/actual/desired slot against
the same retained weapon object before and after reading. Stable partial tuples
are observable with an empty other hand; matching complete two-hand tuples are
limited to exact long guns. Class, opaque player/weapon IDs, cOwner, presence,
both loaded counts and distinct typed reserves must remain stable. Both slots
sharing one reserve produce one reserve readback, never two independent debits.
This sampled consistency cannot establish an atomic transaction or unsampled ABA.

The game bridge rejects retained/faulted hand/weapon overlays. Its new diagnostic
is opt-in through reload tracing, with a 350 ms cadence and process limits of
120 attempts/32 emitted observations. Copied values explicitly mark no synchronous
scope, no proven transfer and no manual admission. Ordinary sessions add no polls.
The separate pure vector classifier requires one caller-retained player/weapon
lease, a lease-derived object epoch and a fresh synchronous operation scope on
both samples. Passive polling supplies zero for those fields and cannot classify
an insertion. Coherent selected +1/matching typed reserve -1, unchanged other
slot/pools, native multi-slot refill and mismatches remain distinct host contracts.
No native setter, reload callback, parameter factory, sound or gesture is enabled
by these policies. New manual integration still needs selective transaction,
opening/port, support-hand and native phase qualification.

`tools/analyze_coj_manual_reload.py` now includes these schema-1 indexed events
in its inventoried finished-run report. It retains both loaded indices and each
distinct reserve pool once, including Lemant's separate rifle/pistol mapping.
Exact classes/capacities, unsigned high-bit IDs, required read-only claims and
numeric clock ordering are checked; malformed/duplicate fields, foreign pools,
invalid counts and unfinished runtime intervals remain rejected observations.
Owner changes discard numeric history. Numeric ID equality cannot establish a
cross-poll Java identity lease: every row keeps object epoch/synchronous scope
zero and transfer, same-object, callback-completion, native-index-choice and
manual-admission claims false. Even apparently matching +1/-1 samples produce
no insertion or transfer classification. Synthetic inventoried-evidence and CLI
fixtures are host tests, not native reload or physical acceptance.

For Winchester, retain the delivered **read-only live observations** of reload
states, loaded/reserve deltas and natural weapon pose. Correlate them with visible
begin/body/end and free support-hand behavior, then establish loading-port
geometry and restoration of two-hand support after
Square, firing and interruption. Current source integrates the guarded native
unit-cycle session and selected-index composites described above, using the
existing provisional grip zone. These implementation paths do not close the
measured loading-port, native playback or physical acceptance gates. Ordinary
non-manual Square fallback and exact-build fail-closed behavior remain separate.

The exact `WeaponRifleWinchester` and `WeaponRifleWinchesterScope` read-only
probe is implemented, host-tested and passively live-observed for both concrete classes.
With `reloadTraceEnabled` it emits `winchester_native_reload` values before body
overlays: both hands' four raw state IDs, active/actual/desired occupancy and
three two-hand flags, native reload/carry/dead status, state-machine animation
ID/current time/duration, `GetAmmoCount(0)` readback and `nAmmoRifle` reserve.
An optional natural root/Holder/left_hand basis is recorded in centimetres; a
missing or overridden natural pose is explicitly `pose_valid=false` while state
observation may continue. A 350 ms idle discovery and bounded ~20 Hz window
around fresh fire/Square intent or a native reload transition supply sample
gaps and raw deltas. Explicit `window_end` events close expired, exhausted,
idle-limited or restarted histories; discovery remains active at 350 ms after
the 220-sample emission cap. Holding fire/reload status does not renew an
exhausted budget; a fresh intent, new observed weapon or new native reload
transition can open another bounded window. Numeric weapon-ID reuse across
normal/scoped classes closes the previous window (`owner_changed`) and starts
fresh ammunition/pose history. The event and bounded window end carry an exact
`weapon_class`; the analyzer rejects class changes without a delimiter, while
legacy schema-1 window ends lacking the class remain valid only for ordinary
Winchester evidence. These sampling policies and analyzer delimiters have host
regressions, without physical acceptance.
In the pinned archive Winchester inherits `WeaponRifle -> WeaponFireAmmo`;
virtual `GetAmmoCount(0)` reads `WeaponFireAmmo.m_iAmmo0Count`, not the base
`Weapon` zero stub. This establishes its static count source. Sparse readback
and reserve deltas still require live HUD/callback correlation before claiming
a native transfer or physical acceptance; count is not per-chamber occupancy.
The observer checks concrete class, native owner, signed/high-bit IDs, same
weapon in all nonempty hand slots and a stable read on both sides. Foreign
weapons, change during the callback, JNI errors and missing native fields fail
closed; scoped visual maps are never interpreted as natural geometry. Unknown
reload state numbers remain unclassified until live evidence arrives. Neither
Square dispatch nor manual admission changes through this observer.

Remaining physical correlation: preserve the delivered ordinary/scoped idle,
firing/reload-state and count/reserve witnesses. Observe visible Square reload
from partially loaded and nearly empty conditions when naturally available.
Inspect each exact class's support-hand release/reacquisition, interrupt by
changing weapons or returning to a menu, and correlate raw states, ammunition,
rifle reserve and animation with visible gameplay. Class-specific native timing,
loading-port geometry and actual playback remain unqualified by host passes.

Readback telemetry now names `reserve_kind` and `reserve_count` before/after.
Legacy `pistol_reserve` fields retain pistol meaning and emit `n/a` for rifle
profiles. Offline analysis correlates typed pools, rejects mixed/unknown pools
and continues to read old inventoried pistol traces. One same-owner native call
must produce loaded +1 and the matching reserve -1 before insertion feedback.
Host fixtures cover both armed hands, owner/recovery rejection, JNI cleanup,
expanded emitted-bytecode admission and typed reserve correlation/restoration.

### Offline remaining-weapon laboratory and authored animation boundary

`tools/coj_offline_manual_reload.py` builds separate, non-installable class
derivatives for exact `WeaponRifleWinchester` or `WeaponPistolVolcanic`. It
accepts only pinned original classes/archive and exports `.class.bin` plus an
explicit unqualified manifest outside the source installation. It has no PAK
installer, launcher flag or runtime admission of its own. Current production
manual composition reuses the guarded emitters separately. Host execution of emitted helpers covers native-callback ordering,
zero-transfer waiting, explicit unit requests, capacity/reserve termination,
cancel/watchdog cleanup and rejection of changed ownership, occupied support,
whole-clip and multi-ammunition contexts. Native scheduling, capacity/transfer
and skin calls remain stand-ins in that interpreter: these tests do not establish
live accounting, hand availability, loading geometry or mechanical playback.

The pure `indexed_reload_prediction.hpp` preflight complements the existing
post-call vector classifier. With an explicit synchronous lease it predicts the
original ascending-index call, distinguishing no transfer, one requested-index
unit, a different-index unit and multiple units. A shared reserve is counted
once. Two empty Remington/SawOff/Derringer slots and two reserve rounds predict
two loaded units; one reserve round chooses index 0. A full other slot can limit
the native call to the remaining empty slot. Lemant still prefers eligible rifle
index 0 before pistol index 1. Predictions never authorize calls or gestures,
change counts/parameters, or replace same-lease post-call readback. Passive
observer samples cannot obtain a prediction. General selective transfer remains
outside the original whole-clip authority path; current manual source instead
uses the separate guarded indexed composite described below.

`tools/coj_indexed_reload.py` separately emits an uncalled in-memory helper from
the complete pinned original archive. It selects one explicit ammo index for
exact Remington/SawOff/Derringer/Lemant profiles, using original indexed loaded
and typed reserve setters rather than the ascending/whole-clip native loop.
Busy precedes virtual reads; full actual/active/desired hand and machine/body21
ownership, parameters, both loaded counts and all three retained reserve
counters/maxima are checked before, between and after writers. Shared ammo pools
are debited once. Partial setter/skin failure or unexplained changes quarantine
without compensation/retry, and finally clears busy while retaining the fault.
This is a new composite transaction tested with original storage/counter
bytecode and modeled native boundaries. It does not add a native selective
API, supervised wait, game event, mechanical animation, loading mouth or runtime
gesture admission. Physical integration still requires those separate contracts.

The separate in-memory `coj_indexed_reload_session.py` derivative now composes
that helper with the original reload request and supervised pre-Clear veto.
Its exact per-family private profile checks the original whole-clip policy;
no parameter or production profile is changed. Insertion requires a retained
Status2 ticket, matching hand/weapon/machine/veto owner and valid native clock,
including inside the unit helper's prewriter proof. A consumed internal permit
and outer exclusion prevent direct unscoped insertion/reentry. After full typed
readback it publishes the native reload event once and rechecks the vector;
the final proof reads the exact retained Java ticket/hand/state fields without
virtual callbacks after the parameter getters. Final capacity/reserve uses the
native zero-transfer close, including an exhausted wait with no unit inserted.
Closing retains its original machine and end-state across callbacks, checks
desired movement again, and never retargets a replaced probe field. Partial effects
quarantine heartbeat and insertion with finally cleanup, without retry/refund.
The outer session also retains both loaded counts, all three typed reserve
amounts, counter objects and their original maximum amounts across the native
closing callbacks. Its post-close proof rechecks the original count/storage
fields, counter identity/owner/maxima, ticket and retained hand/machine state;
unexpected callback changes quarantine the session even if the native close
already committed. All four emitted exact-class derivatives pass the game's
shipped Java 1.4 verifier (`-Xverify:all`), with a corrupted helper rejected by
`VerifyError`. This composition is interpreted-tested with original state/storage bytecode,
but scheduling, native skin and mechanical calls remain modeled. Its default
route adds no loading mouth or per-unit body replay. The isolated output has no runtime
gesture; production manual source separately composes its guarded transaction
with the shared input and presentation path.

An explicit `cycle_animation=True` indexed laboratory variant restarts
body21 after one verified selected unit when another native unit remains.
Remington, SawOff, Derringer and Lemant each retain their exact profile and
whole-clip flag. Only the synchronous same-hand, retained-machine/body Clear
skips its terminating handler; ordinary or foreign completion remains native.
The original Started callback executes `Reload(index,0)` over both indices,
with selected counts, all typed reserve amounts, counter identities/maxima and
ticket/owner fields checked afterward. Readiness returns to Status1 until the
next native pre-Clear wait establishes Status2, so the completed insertion
cannot authorize an immediate second unit. Full/exhausted weapons close without
restarting. This variant writes probe readiness, not native animation clocks.

The retained completion debt survives replay, probe loss and partial exceptions
until native retirement. Reentry cannot transfer, partial effects are quarantined
without compensation, and the original Throwable propagates after transient
scopes clear. Interpreted fixtures execute original Started and storage bytecode,
including nine distinct Lemant units (eight pistol and one rifle), shared pools,
native waiting/close, watchdog, foreign Clear and later ordinary-reload recovery.
All four cycle derivatives pass the shipped Java 1.4 `-Xverify:all`; corrupted
helpers reject. Audio, skin and scheduler endpoints remain modeled, so none of
these checks establishes actual mechanical playback.

`coj_offline_manual_reload.py --indexed-body-cycle --weapon <exact class>`
exports only non-installable `.class.bin` files and an explicit unqualified
manifest outside the original installation. Combining this opt-in with the unit
cycle flag rejects. Production composition reuses the same guarded emitter only
through its canonical indexed endpoint and shared family exclusion/fault guards;
the isolated default builder retains its earlier non-cycle behavior. Integrated
Status1 feedback/gesture recovery has host coverage, while native playback,
per-barrel mouth, ejection and physical acceptance remain separate gates.

The three exact Schofield classes now have a separate **offline whole-clip**
derivative in `tools/coj_clip_reload.py`. The profile accepts only the original
whole-clip, one-index pistol-reserve contract and its already-owned body-21
wait. An insertion uses the original `PawnArmed.WeaponReload(Weapon)` exactly
once, verifies `loaded += min(6-loaded, reserve)` and the matching pistol
reserve debit, then emits the native reload event and verifies readback again.
It closes the native 20/21/22 sequence after the clip operation, including a
short reserve. Exact Java class identity, retained reload ticket, type, capacity
and counter identity are rechecked, as is `Weapon.cOwner == ArmedPlayerBeing`
before and after inventory/event callbacks. Busy or faulted clip transactions
also deny the heartbeat that extends native body 21. Ambiguous effects quarantine
further insertions without retry or refunds. The latest offline derivative also
retains the exact machine/hand across the original closing callbacks and checks
status 3, cancellation, native end state 22, class/owner/counter identity and
the same loaded/reserve vector **after** closing; altered accounting or a
replacement ticket faults the session. Close exceptions retain their original
throwable and fault the session, and callback reentry cannot make a second
transfer. All three exact class derivatives pass the shipped Java 1.4 JVM's
`-Xverify:all`; deliberately corrupting the clip helper produces `VerifyError`.
This is modeled bytecode execution with native scheduling/skin stand-ins.
JVM verification establishes class validity, not native game behavior.
The isolated output has no installable PAK or runtime caller. Production manual
source separately composes the clip helper with retained closing and a shared
pickup/carry/release gesture. Its provisional round bundle is not a qualified
physical clip prop or animation; the original native transfer still supplies
the complete remaining cylinder amount.

The shared long-gun grip policy also has an exact-family host regression for
`WeaponRifleWinchester`, `WeaponRifleWinchesterScope`, `WeaponRifleRemington`
and `WeaponRifleRemingtonSawOff`. Entering native begin/body/end (20/21/22)
or the separate alternate reload bank (148/149/150)
invalidates the two-hand render mapping, cancels support and consumes the old
L1/L2 claims. Returning to idle while L1 is still held cannot reattach;
release and a new physical L1 press are required. This qualifies input/owner
policy in C++ only, not the natural in-game reload pose, finger animation,
loading port or live support-hand recovery. The manual source paths above use
separate native transactions and the shared free-hand gesture; support admission
alone does not qualify their loading geometry or physical playback.

All these current families select `PlayerGunStateMashine`, whose ordinary
reload graph is `20 PlayerSubPairState -> 21 PlayerSubState -> 22
PlayerSubPairState -> 1`. Body 21 is **not looped**. Alternate 148/149/150 states
are separate. Null support weapon slots are statically possible for Winchester,
but the other hand can still be a native animation slave: null references do
not qualify a free tracked hand or restoration after reload.

`tools/coj_reload_animation_inventory.py` reads both pinned original archives
and inventories authored equipment tracks, include/alias provenance, state-time
definitions and concrete class/ammo metadata. It exports only metadata; it does
not play animations, decode ANM payloads or write frames/clocks. Missing or
ambiguous definitions remain unknown. Equipment and player tracks are distinct:
Winchester's weapon reload ranges are 0–10/10–18/18–28, whereas its player
ranges are 0–30/30–54/54–84, all authored at 30 fps. Native state timing is a
separate contract:

| Family | Authored ordinary begin/body/end state times, seconds |
| --- | --- |
| Winchester / Volcanic | .33333333 / .35 / .33333333 |
| Remington / SawOff | 0 / .8 / 1.0 |
| Derringer | 0 / .4 / .6 |
| Lemant | .3 / .35 / .3 |
| Schofield | 0 / .4 / .4 |

An absent begin declaration leaves its zero-initialized state time at zero;
the begin callback can still execute. Frame ranges do not determine native
state duration, runtime multipliers or a loading-mouth pose.

Direct `StateMashine.SetCurrentState(body21)` has no same-state early return:
it runs Clear/Finished then Set/Started, bypassing the Update pre-Clear veto.
Original finish can transfer ammunition again. The persistent zero-transfer
guard prevents that debit, but result=false still changes desired21 to movement,
invalidating the session. Host bytecode coverage reproduces this failure of naive
replay. Started also increments important-state bookkeeping and calls
`Weapon.Reload(index,0)` for every index, potentially playing body audio and
writing native ammo skin despite unchanged counts. `ReloadRotate` instead
belongs to ReloadEnd completion, not body replay. An accepted insertion may
already have initiated closing on full/empty reserve. It cannot authorize a
replay into a retired owner.

The isolated Winchester/Volcanic derivative now has an optional per-unit native
body-cycle transaction. It acquires a reentry guard before virtual eligibility
reads and retains player/weapon/hand/machine ownership. One original
`PawnArmed.WeaponReload(Weapon)` call must produce loaded +1 and matching reserve
-1 with unchanged capacity, type and counter identity before the game event is
published. Readback is repeated after callbacks and again after each native
`GetWeaponMaxAmmoToReload` query: an injected reserve mutation during this query
previously allowed body21 to restart before the transaction faulted. The native
result is retained in a separate local while the readback runs, keeping verifier
branch stacks consistent. Full capacity or exhausted
reserve closes normally; otherwise only the expected same-body Clear suppresses
the terminating completion, and original Set/Started reinitializes the body.
The self-Clear guard now persists until `SetCurrentState` returns and records
whether body21 completion actually occurred. Owner/probe loss during a nested
callback must not fall through to the original completion and silently transfer
another cartridge. A failed transaction tries native end22 only for the retained
same-hand state machine, same current weapon and an available exact close state,
while suppressing its body21 Clear; this also covers a probe disappearing after
the game event but before body replay. Ambiguous or foreign ownership still
quarantines the helper, and closing cannot be claimed if the native end state
is unavailable. These cases were reproduced with emitted callback bytecode;
real JVM scheduling, concurrent callbacks and physical playback are unproven.
No desired-state write, animation frame/time setter or inventory compensation is
introduced. The next native pre-Clear wait is required for another insertion.
An independent exact-class offline `WeaponRifleWinchesterScope` profile now shares
Winchester's proven one-index, 12-round rifle-accounting and guarded body-cycle
*code*, without promoting its own animation, support-hand reacquisition or R3
optics. The original `code.pak` hash remains mandatory, and this additional
profile produces only isolated class derivatives, never a runtime PAK.
Exceptions clear retained scope references and rethrow; uncertain partial writes
quarantine further insertion/renewal for that player instance without retry.
Interpreted fixtures execute original transfer and state/callback bytecode for
**both exact Winchester classes**, including ten sequential unit insertions per
class, zero immediate duplicates, per-round native completion waits, final end22
and retained loaded/reserve accounting. Both profiles reject a changed reserve
counter, lost probe during synchronous body Clear, canceled ownership after the
reload event and probe loss during body start: no second debit is permitted on
the subsequent update. Both independent `cycle_animation` derivatives pass the
shipped Java 1.4 `-Xverify:all`; each deliberately corrupted helper produces
`VerifyError`. The emitted class bytes differ by exact-class selector while the
machine derivative remains shared. Original ammo model/optics and grip ownership
are still class-specific; these test doubles do not inspect a physical port.
The verifier checks class loading and stack safety, while native
storage/skin/scheduling remain test doubles. This is an offline
derivative; current production composition reuses its guarded transaction with
separate runtime admission, still without validated game animation playback.

Forcing desired21 back after a callback could overwrite real cancellation. Native reload-frame
notification absence and audio timing remain unqualified; the demonstrated ammo
event owner is Java state completion. These static findings and host tools do
not promote any physical gate.
