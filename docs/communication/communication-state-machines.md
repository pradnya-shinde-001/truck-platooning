# Communication State Machines (DPS Task 1)

Work package: DPS – Task 1 (model-based specification of the communication behaviour)
Diagrams: docs/diagrams/design/state-machines/

## 1. Purpose

These state machines specify the complete state-dependent reactive communication behaviour of the trucks for UC-01 Joining a Platoon, UC-02 Leaving a Platoon and UC-03 Maintaining a Safe Distance (with communication failure as its exceptional behaviour). They refine the activity diagrams and implement the protocol of:

- v2v-communication-architecture.md (protocol steps, section 5)
- v2v-message-structure.md
- message-validation-and-ordering.md
- communication-timeout-and-failure-detection.md

## 2. Notation

A state machine models the complete state-dependent reactive behaviour of a component. Activities are invoked on transitions, on entry and exit of states, and as do activities while in a state; composite states contain nested sequential or concurrent states.

| Element | Notation used |
|---|---|
| Diagram frame | stm <Name> |
| Initial / final pseudostate | filled circle / bullseye |
| State | rounded rectangle; name compartment and, where needed, an internal compartment |
| Transition | open arrow labelled event [guard] / action |
| Change event / time event | when (condition) / after(t) |
| Internal activities | entry / …, do / …, exit / … in the internal compartment below the state name |
| Internal transitions | event [guard] / action in the internal compartment (handled without leaving the state) |
| Composite state | state that contains its substates and has its own initial pseudostate |
| Concurrent regions | composite state divided by a dashed line; each region has its own initial pseudostate (lead truck only) |
| Comment | note with folded corner, attached with a solid line |

Instantaneous actions (sending an acknowledgement, updating a list, incrementing the version) are transition actions, not states. send X means sending message X of the catalogue.

Retransmission pattern used in all three machines: a state that waits for an acknowledgement starts T_ack on entry and stops it on exit. receiveMessageAck stops the retransmission. after(T_ack) [no ack and retries < MAX_RETRIES] resends the same message (same message_id and correlation_id). after(T_ack) [no ack and retries = MAX_RETRIES] leaves the state with a defined outcome (driver notified, result NOT_CONFIRMED, or back to the previous stable state).

## 3. Diagrams

| Diagram | Files | Component |
|---|---|---|
| stm LeadTruckMembershipCommunication | stm_LeadTruckMembershipCommunication.drawio / .png | Membership coordination and distance-report supervision on the lead truck |
| stm FollowerMembershipCommunication | stm_FollowerMembershipCommunication.drawio / .png | Join, leave and membership configuration on each follower |
| stm FollowerDrivingCommunication | stm_FollowerDrivingCommunication.drawio / .png | VEHICLE_STATUS link to the immediate predecessor: reception, freshness, degradation and recovery |

Three component state machines cover the whole communication behaviour; the lead's own status sending is a do activity of A, so no further machine is needed.

## 4. A – LeadTruckMembershipCommunication

Top level: Operational → final on shutdown. Operational is a composite state with two orthogonal regions.

Why concurrency here: DISTANCE reports arrive every control cycle from every follower, also while a join or leave is in progress, and a missing report must be detected during an operation (it suspends a running departure). Membership coordination and distance supervision therefore really run at the same time. The followers' machines B and C are separate machines rather than regions because they belong to different components; inside B and C no concurrency is needed, so they use plain sequential composite states.

Operational internal compartment (valid in every substate):

- do / sendVehicleStatus() – the lead's own VEHICLE_STATUS to the first follower of its authoritative topology.
- receiveMessage [invalid] / discard() – checks C1–C12 of message-validation-and-ordering.md.
- receiveRequest [duplicate] / send MESSAGE_ACK; resendLastResponse() – duplicate means a message_id that was already processed.
- receiveRequest [operation open] / send MESSAGE_ACK; send reject(OPERATION_IN_PROGRESS) – only one membership change at a time. Inside Idle the more specific transitions of Idle apply.

Region MembershipCoordination

| State | Meaning |
|---|---|
| Idle | No membership operation open. Rejects requests directly when the platoon is full, the sender is not a member, or a distance report is missing. Keeps retransmitting a sent JOIN_REJECT / LEAVE_REJECT until its MESSAGE_ACK arrives or MAX_RETRIES is reached (driver notified) |
| JoinProcessing (composite) | EvaluatingJoin (entry: request driver approval; when reportMissing becomes true before the decision: JOIN_REJECT(COMMUNICATION_ERROR) → Idle) → AwaitingJoinComplete (entry / exit: start / stop T_join_manoeuvre; retransmits JOIN_ACCEPT until MESSAGE_ACK). An accepted join continues even if a report goes missing, because the joining truck already drives on local sensors |
| LeaveProcessing (composite) | EvaluatingLeave (entry: request driver approval; when reportMissing before the decision: LEAVE_REJECT(COMMUNICATION_ERROR) → Idle) → SupervisingDeparture (do: supervise the separation with DISTANCE; retransmits LEAVE_ACCEPT until MESSAGE_ACK; when (reportMissing) / suspendDeparture(), when (not reportMissing) / resumeDeparture()) |
| WaitingForMembershipConfirmation | Entered after JOIN_COMPLETE / LEAVE_COMPLETE has been acknowledged, the membership list updated, the version incremented and MEMBERSHIP_UPDATE sent to every affected follower. Records APPLIED / REJECTED per follower and retransmits only to followers that have not answered |

Result of an update: CONFIRMED (all APPLIED), REJECTED (at least one REJECTED) or NOT_CONFIRMED (acks still missing after MAX_RETRIES; driver notified). The result is recorded separately from the physical membership; nothing is rolled back, because the truck has physically joined or left. If the only follower leaves, there are no affected followers, so "all affected followers answered" is true at once.

Region DistanceSupervision (FR-07, NFR-05)

| State | Meaning |
|---|---|
| DistanceReportsValid | do / superviseDistanceReports(); every valid report (age ≤ T_distance_max) is stored |
| DistanceReportMissing | No valid report from a follower for T_distance_timeout; driver alerted (entry). The guard reportMissing in the other region blocks new requests, rejects requests still waiting for the driver's decision, lets an accepted join continue and suspends a running departure. Left when all flagged followers have recovered (N_recovery consecutive valid reports); flags are cleared on exit and a suspended departure resumes |

## 5. B – FollowerMembershipCommunication

| State | Meaning |
|---|---|
| Outside | Not in the platoon (initial). Entry: clear membership configuration |
| Joining (composite) | Duplicate JOIN_ACCEPT / JOIN_REJECT (retransmitted by the lead) is answered with MESSAGE_ACK again |
| Joining.Requesting | JOIN_REQUEST sent; retransmitted until MESSAGE_ACK; waiting for JOIN_ACCEPT / JOIN_REJECT. No ack after MAX_RETRIES → Outside, driver notified |
| Joining.JoinManoeuvre | Accepted; physical manoeuvre requested from the control behaviour; do: monitor its result |
| Joining.AwaitingMembershipUpdate | Physically joined, JOIN_COMPLETE sent and retransmitted until MESSAGE_ACK; T_update_wait started. Not yet a member. An invalid MEMBERSHIP_UPDATE is answered with MEMBERSHIP_ACK(REJECTED). No MESSAGE_ACK after MAX_RETRIES, or no MEMBERSHIP_UPDATE within T_update_wait → MembershipUnresolved |
| MembershipUnresolved | Physically joined, membership not confirmed. Entry: notify the driver and tell the control behaviour (MEMBERSHIP_UNRESOLVED), which keeps the safe gap with local sensors only. A late valid MEMBERSHIP_UPDATE (the lead keeps retrying) is applied and acknowledged → Member. Otherwise the driver commands a separation (leaveCommand / requestLeaveManoeuvre()); after manoeuvreCompleted → Outside. The truck never drops back to Outside just because a timer expired |
| Member (composite) | Entered only when the first valid MEMBERSHIP_UPDATE has been applied and MEMBERSHIP_ACK(APPLIED) sent. Internal transitions implement the membership-version rules (newer → apply + APPLIED; same version → resend ACK without applying twice; older / invalid → REJECTED) |
| Member.InPlatoon | Normal membership |
| Member.LeaveRequested | LEAVE_REQUEST sent and retransmitted until MESSAGE_ACK; waiting for the decision. Reject or no ack after MAX_RETRIES → InPlatoon |
| Member.LeaveManoeuvre | Departure accepted; physical manoeuvre requested; do: monitor its result |
| AwaitingLeaveAck | Physically left, LEAVE_COMPLETE sent and retransmitted until MESSAGE_ACK; then Outside. If the ack never comes, it still goes to Outside after MAX_RETRIES and the driver is notified: a truck that has physically left never becomes a member again. It does not wait for the MEMBERSHIP_ACKs of the remaining followers, the lead tracks those |

Three things are kept apart. Physical membership: where the truck actually drives (after JOIN_COMPLETE it is physically in the platoon, after LEAVE_COMPLETE it is not). Logical membership configuration: the predecessor / successor the truck has applied (only in Member). Update acknowledgement status: CONFIRMED, REJECTED or NOT_CONFIRMED, recorded by the lead. Physical joining (JoinManoeuvre, AwaitingMembershipUpdate, MembershipUnresolved) and logical membership (Member) are separate states. The manoeuvres themselves are executed by the control behaviour (DPS Task 2). This machine only requests them and reacts to manoeuvreCompleted / manoeuvreAborted.

## 6. C – FollowerDrivingCommunication

| State | Meaning |
|---|---|
| NoPredecessorLink | No predecessor assigned (initial). Entry: clear the status session |
| Active (composite) | do: receive and validate VEHICLE_STATUS (sender = predecessor, platoon, sequence, timestamp), monitor the status timeout, send own VEHICLE_STATUS to the immediate follower (if any), send DISTANCE to the lead. predecessorChanged re-enters Active, which restarts at WaitingForStatus |
| Active.WaitingForStatus | Session started, no valid status yet. Uses the same thresholds as later: no valid status for T_status_max → StatusDelayed, then T_status_timeout → CommunicationLost |
| Active.NormalCommunication | Valid status within T_status_max; each valid status is stored as the last accepted status |
| Active.StatusDelayed | Degraded: no valid status for T_status_max |
| Active.CommunicationLost | No valid status for T_status_timeout; control behaviour notified (COMM_LOST) |
| Active.Recovering | Valid messages resumed; N_recovery (3) consecutive valid messages needed. An invalid message or a new timeout goes back to CommunicationLost |

The safe-distance algorithm and the reaction to COMM_LOST (local-sensor-only control, emergency braking, safe stop) are not part of this machine; they belong to DPS Task 2.

## 7. Traceability

### 7.1 Protocol steps → state machines

| Protocol step (architecture §5) | Lead (A) | Follower (B / C) |
|---|---|---|
| Join 1–2 JOIN_REQUEST, MESSAGE_ACK | Idle → EvaluatingJoin | Outside → Requesting |
| Join 3–5 capacity, approval, decision | guard n < n_max; EvaluatingJoin → AwaitingJoinComplete / → Idle | – |
| Join 6–8 ACK of decision, manoeuvre | – | Requesting → JoinManoeuvre / → Outside |
| Join 9–10 JOIN_COMPLETE, MESSAGE_ACK | AwaitingJoinComplete → WaitingForMembershipConfirmation | JoinManoeuvre → AwaitingMembershipUpdate (retransmits JOIN_COMPLETE until MESSAGE_ACK) |
| Join 11–15 version, MEMBERSHIP_UPDATE, MEMBERSHIP_ACK | WaitingForMembershipConfirmation → Idle | B: AwaitingMembershipUpdate → Member (T4), Member internal transition (T3); C: predecessorAssigned |
| Leave 1–5 request, ACK, decision | Idle → EvaluatingLeave → SupervisingDeparture / → Idle | InPlatoon → LeaveRequested → LeaveManoeuvre / → InPlatoon |
| Leave 7 departure supervision | SupervisingDeparture do activity, DistanceSupervision region | LeaveManoeuvre |
| Leave 8–9 LEAVE_COMPLETE, MESSAGE_ACK | SupervisingDeparture → WaitingForMembershipConfirmation | LeaveManoeuvre → AwaitingLeaveAck → Outside |
| Leave 10–14 version, updates, ACKs | WaitingForMembershipConfirmation → Idle | Member internal transition (T1, T3); C: predecessorChanged |
| Safe distance, status link | do / sendVehicleStatus() | C: Active |
| Communication failure (exception of UC-03) | DistanceReportMissing | C: WaitingForStatus, StatusDelayed, CommunicationLost, Recovering |

### 7.2 Activity diagrams → state machines

| Activity diagram element | State machine |
|---|---|
| Joining: Send/Receive JOIN_REQUEST, Check Constraints (n < n_max) & Notify Driver | A: Idle → EvaluatingJoin (guard n < n_max, entry requestDriverApproval()) |
| Joining: Driver approves? → JOIN_REJECT / Assign Rear Position → JOIN_ACCEPT | A: joinDecision[rejected] / joinDecision[approved] |
| Joining: Match Speed, Safe Gap & Sync, [Timeout / Cut-in] Abort Join | B: JoinManoeuvre, manoeuvreAborted [timeout or cut-in]; A: after(T_join_manoeuvre) |
| Joining: Send JOIN_COMPLETE, Add T_n+1 & Update Size | B: JoinManoeuvre → AwaitingMembershipUpdate; A: addMember(); version++ |
| Leaving: truckID ∈ platoonMembers, LEAVE_REJECT | A: Idle self-transition / EvaluatingLeave |
| Leaving: DISTANCE received AND messageAge ≤ T_timeout, currentDistance ≥ safeDistance, Suspend departure | A: SupervisingDeparture do activity, when (reportMissing) / suspendDeparture() |
| Leaving: removeMember, Send REAR_TRUCK, LEAVE_ACCEPT | A: removeMember(); send MEMBERSHIP_UPDATE (see 8.1 for the differences) |
| Maintaining a Safe Distance: Receive JOIN_ACCEPT (start), Receive LEAVE_ACCEPT (end), Send DISTANCE | B: Member; C: Active do sendDistanceReport() |

## 8. Related artifacts and open points

Sequence diagrams are drawn from this protocol: message order in v2v-communication-architecture.md section 5, messages and fields in v2v-message-structure.md, acknowledgement and retransmission rules in message-validation-and-ordering.md.

### 8.1 Activity diagrams

| Diagram | Relation to the protocol |
|---|---|
| Joining a Platoon (joining_a_platoon.drawio) | Stays at a higher level and ends with JOIN_COMPLETE and adding the new truck. The membership update that follows (MEMBERSHIP_UPDATE to T_n+1 and T_n, MEMBERSHIP_ACK) and the MESSAGE_ACKs are specified by the protocol in v2v-communication-architecture.md section 5 and by machines A and B |
| Leaving a Platoon (UC02_Leaving_a_Platoon.png) | Still uses REAR_TRUCK and sends LEAVE_ACCEPT after the separation; to be updated with LEAVE_COMPLETE, MESSAGE_ACK and MEMBERSHIP_UPDATE / MEMBERSHIP_ACK to the affected followers. "authorizeSeparationStep / performSeparationStep" has no message in the catalogue |
| Maintaining a Safe Distance (MaintainSafeDistance_Activity.drawio) | Matches DISTANCE and the 100 ms cycle. Its DISTANCE = truck_id, currentDistance, safeDistance corresponds to sender_id, current_distance_m, safe_distance_m. The communication-failure behaviour is specified by machine C and communication-timeout-and-failure-detection.md |

### 8.2 Requirements

No requirement conflicts with the protocol. FR-07 and NFR-05 justify keeping DISTANCE. NFR-05's Ttimeout has no value yet (T_distance_timeout).

### 8.3 Design decisions

| Question | Decision |
|---|---|
| DISTANCE freshness | Two parameters: T_distance_max (age of one report, check C8) and T_distance_timeout (missing report stream, NFR-05) |
| Unsuccessful join | No abort message. The lead closes the join with after(T_join_manoeuvre) and notifies its driver; the follower aborts locally (manoeuvreAborted) and returns to Outside. A late JOIN_COMPLETE for the closed operation is discarded (check C11) |
| Membership update recipients | Every remaining follower whose predecessor or successor changes (list in v2v-communication-architecture.md). Middle leave: predecessor and successor; rear: previous follower (successor null); first follower: its successor; only follower: nobody |
| Two changes at the same time | Not allowed. A request while another operation is open is answered with MESSAGE_ACK and a reject with reason OPERATION_IN_PROGRESS; the truck can ask again later. No extra message type is needed |

### 8.4 Open points

| Item | Status |
|---|---|
| T_ack, MAX_RETRIES, T_membership_msg_max, T_join_manoeuvre, T_distance_max, T_distance_timeout, T_update_wait | Values open (starting values 100 ms for T_ack and 3 for MAX_RETRIES). T_update_wait must be longer than (MAX_RETRIES + 1) × T_ack |
| T_status_period 10 ms, T_status_max 30 ms, T_status_timeout 50 ms, N_recovery 3 | Starting values, to be validated in simulation |
| Truck in MembershipUnresolved that separates on the driver's command | The lead learns about it only through missing DISTANCE / missing MEMBERSHIP_ACK |
| LEAVE_COMPLETE never reaches the lead | The lead stays in SupervisingDeparture; there is no departure timeout (none in the requirements or activity diagram) |
| Lead closes a join by timeout while the follower is still completing it | The follower's JOIN_COMPLETE is discarded and never acknowledged, so it goes to MembershipUnresolved after MAX_RETRIES and the driver resolves it |
| No message to suspend a departure manoeuvre that is already running | Leaving truck relies on its own local safety control |
| Short gap in VEHICLE_STATUS for the successor between LEAVE_COMPLETE and the applied MEMBERSHIP_UPDATE | May cause StatusDelayed; handled by the normal timeout logic |
