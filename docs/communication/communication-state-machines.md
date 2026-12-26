# Communication State Machines

The communication behaviour is represented by three state machines. A fourth one describes the follower's longitudinal control:

| Diagram | Responsibility |
|---|---|
| stm_LeadTruckMembershipCommunication | Lead processes join/leave requests, updates the platoon configuration and waits for acknowledgements |
| stm_FollowerMembershipCommunication | Follower requests to join/leave and applies platoon updates |
| stm_FollowerDrivingCommunication | Follower receives, checks and stores predecessor status and detects delayed or lost driving communication |
| stm_FollowerLongitudinalController | Follower keeps a safe distance to its predecessor with local sensors and the predecessor status, uses local sensors only while no valid status is available, and brakes in a local emergency |

## Main protocol correspondence

- After JOIN_COMPLETE, the lead sends PLATOON_UPDATE to the joining follower and the previous last follower.
- After LEAVE_COMPLETE, the lead sends PLATOON_UPDATE to every remaining follower whose predecessor or successor changed.
- Each affected follower applies the new configuration and returns PLATOON_ACK.
- MESSAGE_ACK confirms message receipt; PLATOON_ACK confirms application of the configuration.
- Driving communication is reinitialised when a follower applies a new predecessor configuration.
- The lead waits for MESSAGE_ACK after every decision, including JOIN_REJECT and LEAVE_REJECT, and retransmits by the retry policy. MESSAGE_ACK of an accept only stops the retransmission; JOIN_COMPLETE and LEAVE_COMPLETE are the separate events for the physical join or departure.
- In WaitingForPlatoonConfirmation the lead tracks PLATOON_ACK per affected follower, records a rejecting follower and its reason, resends PLATOON_UPDATE only to followers whose ack is missing and ends with CONFIRMED, REJECTED or NOT_CONFIRMED.
- The follower becomes InPlatoon only after applying a valid PLATOON_UPDATE; older or invalid updates are answered with PLATOON_ACK(REJECTED) and a reason. A physical departure is never reversed because an acknowledgement is missing.
- A predecessor change resets the driving session to WaitingForStatus. Invalid, stale, duplicate or out-of-order VEHICLE_STATUS and messages from the old predecessor are discarded without changing the watchdog or the recovery count of the controller. This discard rule is to be confirmed for UC-03.
- Local sensors remain available when predecessor communication is delayed or lost.
- The follower driving machine only receives, checks and stores VEHICLE_STATUS. The Follower Longitudinal Controller alone decides whether the stored status is valid, counts the valid messages and selects the fallback; speed and safe-distance control are in the controller state machine (stm_FollowerLongitudinalController).

stm_FollowerLongitudinalController stays separate from communication monitoring. Distance control starts with a received PLATOON_UPDATE and ends when LEAVE_COMPLETE is sent. In every control cycle it checks the age (T_status_timeout) and the sender of the stored VEHICLE_STATUS, and it returns from Recovery to NormalFollowing after N_recovery consecutive valid messages. How invalid or unavailable sensor readings are handled while following is not specified in the requirements and remains an open design assumption.

No extra message reports MembershipUnresolved to the lead: the lead already records NOT_CONFIRMED for missing PLATOON_ACK. What the joining truck does if no valid PLATOON_UPDATE arrives is an open point of UC-01.

The existing graphical membership machines predate the UC-02 refinement below. The detailed message fields and timeout behaviour are specified in communication-protocol.md and communication-timeout-and-failure-detection.md.

## UC-02 transition requirements for the next diagram revision

| Role | Event and guard | Action and next state |
|---|---|---|
| Lead | LEAVE_REQUEST | Evaluate membership, ordered pairs, freshness, gaps and driver decision. Reject on failure or send LEAVE_ACCEPT |
| Lead | Acceptance acknowledged | Prepare affected followers and await receipt acknowledgements |
| Lead | Supervising departure | Defer on insufficient gap. Grant one eligible step and await SEPARATION_STATUS. On CLEAR verify remaining evidence and send FINISH |
| Departing follower | LEAVE_ACCEPT | Acknowledge and wait for PROCEED. Report IN_PROGRESS or CLEAR after a step |
| Departing follower | FINISH after CLEAR | Send LEAVE_COMPLETE, activate independent control and track receipt separately |
| Lead | Valid LEAVE_COMPLETE | Remove once, increment version and update changed links |
| Remaining follower | SEPARATION_PREPARE then PLATOON_UPDATE | Monitor continuously. Apply links only on a valid update, notify control and return PLATOON_ACK |
| Lead | Missing or rejected application | Keep configuration pending until reconciled |
| Lead | Required evidence lost during supervision | Suspend and retain membership pending reconciliation |

See communication-protocol.md §5 for guards, message ordering and exceptions.
