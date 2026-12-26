# Communication Timeouts and Failure Handling

All values below are configurable simulation parameters. The initial values are simulation assumptions, not certified safety values.

## 1. Timing parameters

| Parameter | Meaning | Initial value |
|---|---|---|
| T_status_period | Period for sending VEHICLE_STATUS | to be agreed |
| T_status_max | Maximum age of one accepted predecessor status | to be agreed |
| T_status_timeout | Time without a valid predecessor status before communication is considered lost | to be agreed |
| T_distance_period | Period for sending DISTANCE | to be agreed |
| T_distance_max | Maximum age of one accepted distance report | to be agreed |
| T_distance_timeout | Time without a valid fresh distance report before the lead flags the follower | to be agreed |
| T_ack | Wait time for an acknowledgement before retry | 500 ms |
| MAX_RETRIES | Maximum number of retransmissions after the first transmission; a message is sent at most 1 + MAX_RETRIES times | 3 |
| T_membership_msg_max | Maximum age of an accepted membership message or acknowledgement; longer than (1 + MAX_RETRIES) × T_ack | 3 s |
| T_join_manoeuvre | Maximum time allowed for physical joining | to be agreed |
| T_update_wait | Maximum time the joining truck waits for its first valid PLATOON_UPDATE | 5 s |
| N_recovery | Consecutive valid messages needed to confirm recovery, for VEHICLE_STATUS and DISTANCE | 3 |

## 2. Acknowledgements and retries

- JOIN_REQUEST, JOIN_ACCEPT, JOIN_REJECT, JOIN_COMPLETE, LEAVE_REQUEST, LEAVE_ACCEPT, LEAVE_REJECT and LEAVE_COMPLETE expect MESSAGE_ACK.
- PLATOON_UPDATE expects a separate PLATOON_ACK from each affected follower.
- If an acknowledgement is not received within T_ack, retransmit the same message, up to MAX_RETRIES. This also applies to JOIN_REJECT and LEAVE_REJECT sent by the lead.
- MESSAGE_ACK for JOIN_ACCEPT or LEAVE_ACCEPT only stops the retransmission. The join or leave is completed only by JOIN_COMPLETE or LEAVE_COMPLETE.
- Acknowledgements (MESSAGE_ACK and PLATOON_ACK) are not acknowledged themselves.
- Retry only the update recipients whose acknowledgements are still missing.
- A PLATOON_ACK(REJECTED) is recorded with the follower ID and the reason. If any affected follower rejects, the result is REJECTED and the lead driver is notified.
- After retries are exhausted, record the result as NOT_CONFIRMED and notify the lead driver.
- A duplicate request must not execute the operation twice; resend the previous response.

## 3. Status and distance monitoring

- Discard an individual VEHICLE_STATUS older than T_status_max. The follower continues distance control using local sensors.
- If the last valid predecessor status becomes older than T_status_max, the status is delayed. If no valid status arrives within T_status_timeout, indicate communication loss to the Follower Longitudinal Controller, which uses the local-sensor fallback behaviour defined by the control state machine.
- After a loss, N_recovery consecutive valid VEHICLE_STATUS messages are needed before the controller is told that valid predecessor information is available again. Invalid, stale, duplicate or out-of-order messages are discarded and change neither the count nor the watchdog. A new timeout during recovery resets the count.
- Discard an individual DISTANCE report older than T_distance_max.
- If no valid fresh DISTANCE report arrives within T_distance_timeout, the lead flags that follower and alerts the driver.
- N_recovery consecutive valid reports clear the distance-report flag.

## 4. Membership update handling

- PLATOON_UPDATE contains the new predecessor, successor and platoon_version.
- A follower applies only a valid newer version and responds with PLATOON_ACK(APPLIED).
- An invalid or older update is not applied and receives PLATOON_ACK(REJECTED) with a reason.
- A duplicate update is not applied again; resend the previous acknowledgement.
- If a follower does not acknowledge, the lead retries the update to that follower only. Missing acknowledgement does not undo a physical join or departure.
- If the joining truck gets no MESSAGE_ACK for JOIN_COMPLETE after MAX_RETRIES, or no valid PLATOON_UPDATE within T_update_wait, it goes to MembershipUnresolved: the driver is notified and the truck does not return to outside on its own.

## 5. Connection failures

- If the lead connection is lost, the follower continues local safe-distance control. Join/leave operations cannot be completed until communication is restored.
- If the predecessor connection is lost, the follower uses local sensors while attempting to restore the connection.
- After a predecessor change, the follower starts a new status session in WaitingForStatus and rejects status messages from the old predecessor.
- Invalid, stale, duplicate or out-of-order messages must not update accepted data, reset a watchdog or change the recovery count.

## 6. Emergency braking and communication failures

Emergency braking (UC04) uses only local sensors, so none of the timeouts above starts, delays or ends it.

- It works in the same way while V2V communication is available, delayed or lost. A missing or stale VEHICLE_STATUS never prevents it.
- An active brakeRequest has priority over the local-sensor fallback and over normal distance control.
- COMM_LOST and COMM_RESTORED do not end an active emergency. The driving communication keeps monitoring VEHICLE_STATUS and counting valid messages as usual.
- Braking ends only when the release conditions are confirmed with valid local sensor data. After that the follower goes to Recovering. If the latest reported communication state is COMM_LOST, it continues with the local-sensor fallback.
- A truck that brakes in an emergency continues to send its periodic messages. Open join or leave operations keep their own timeouts.

The time limit for emergency braking, Temergency, is a requirement on the local safety function (NFR-07) and not a communication timeout. Its value is to be agreed.
