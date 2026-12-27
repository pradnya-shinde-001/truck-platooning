# Communication Timeouts and Failure Handling

All values below are configurable simulation parameters. The initial values are simulation assumptions, not certified safety values.

## 1. Timing parameters

| Parameter | Meaning | Initial value |
|---|---|---|
| T_status_period | Period for sending VEHICLE_STATUS | to be agreed |
| T_status_max | Maximum age of one accepted predecessor status | to be agreed |
| T_status_timeout | Maximum age of the last valid predecessor status before communication is considered lost. This is T_max in UC-03 | to be agreed |
| T_distance_period | Period for sending DISTANCE | to be agreed |
| T_distance_max | Maximum age of one accepted distance report | to be agreed |
| T_distance_timeout | Time without a valid fresh distance report before the lead flags the follower | to be agreed |
| T_ack | Wait time for an acknowledgement before retry | 500 ms |
| MAX_RETRIES | Maximum number of retransmissions after the first transmission; a message is sent at most 1 + MAX_RETRIES times | 3 |
| T_membership_msg_max | Maximum age of an accepted membership message or acknowledgement; longer than (1 + MAX_RETRIES) × T_ack | 3 s |
| T_step | Upper bound on one movement permission, shortened by evidence expiry | to be agreed |
| T_leave_manoeuvre | Maximum interval from first LEAVE_ACCEPT transmission to valid LEAVE_COMPLETE, never restarted by retries | to be agreed |
| T_join_manoeuvre | Maximum time allowed for physical joining | to be agreed |
| T_update_wait | Maximum time the joining truck waits for its first valid PLATOON_UPDATE | 5 s |
| N_recovery | Consecutive valid messages needed to confirm recovery, for VEHICLE_STATUS (counted by the Follower Longitudinal Controller) and DISTANCE (counted by the lead) | 3 |

## 2. Acknowledgements and retries

- SEPARATION_PREPARE, SEPARATION_STATUS, SEPARATION_CONTROL(FINISH), JOIN_REQUEST, JOIN_ACCEPT, JOIN_REJECT, JOIN_COMPLETE, LEAVE_REQUEST, LEAVE_ACCEPT, LEAVE_REJECT and LEAVE_COMPLETE expect MESSAGE_ACK.
- PLATOON_UPDATE expects a separate PLATOON_ACK from each affected follower.
- If an acknowledgement is not received within T_ack, retransmit the same message, up to MAX_RETRIES. This also applies to JOIN_REJECT and LEAVE_REJECT sent by the lead.
- MESSAGE_ACK for JOIN_ACCEPT or LEAVE_ACCEPT only stops the retransmission. The join or leave is completed only by JOIN_COMPLETE or LEAVE_COMPLETE.
- Acknowledgements (MESSAGE_ACK and PLATOON_ACK) are not acknowledged themselves.
- Retry only the update recipients whose acknowledgements are still missing.
- A PLATOON_ACK(REJECTED) is recorded with the follower ID and the reason. If any affected follower rejects, the result is REJECTED and the lead driver is notified.
- After retries are exhausted, record the result as NOT_CONFIRMED and notify the lead driver.
- A duplicate request must not execute the operation twice; resend the previous response.

## 3. Status and distance monitoring

- Discard an individual VEHICLE_STATUS older than T_status_max. Distance control continues with the last valid status as long as that status is not older than T_status_timeout.
- If the last valid predecessor status becomes older than T_status_max, the status is delayed. If no valid status arrives within T_status_timeout, communication is lost.
- The driving communication only receives, checks and stores VEHICLE_STATUS. The Follower Longitudinal Controller decides about fallback and recovery. In every control cycle it checks that a stored status exists, comes from the current predecessor and is not older than T_status_timeout. If not, it sets validCount = 0 and changes to CommunicationFallback, which uses local sensors only.
- After a loss, the controller changes to Recovery with the first valid status and returns to NormalFollowing after N_recovery consecutive valid messages. Each new message counts once. If the stored status becomes too old during recovery, the count starts again.
- Invalid, stale, duplicate or out-of-order messages are discarded on receipt and change neither the count nor the watchdog. This rule is to be confirmed for UC-03.
- Discard an individual DISTANCE report older than T_distance_max.
- If no valid fresh DISTANCE report arrives within T_distance_timeout, the lead flags that follower and alerts the driver.
- N_recovery consecutive valid reports clear the distance-report flag.

## 4. Membership update handling

- PLATOON_UPDATE contains the new predecessor, successor and platoon_version.
- A follower applies only a valid newer version and responds with PLATOON_ACK(APPLIED).
- An invalid or older update is not applied and receives PLATOON_ACK(REJECTED) with a reason.
- A duplicate update is not applied again; resend the previous acknowledgement.
- If a follower does not acknowledge, the lead retries the update to that follower only. Missing acknowledgement does not undo a physical join or departure.
- If the joining truck gets no MESSAGE_ACK for JOIN_COMPLETE after MAX_RETRIES, or no valid PLATOON_UPDATE within T_update_wait, it goes to MembershipUnresolved: the truck does not return to outside on its own. What happens if no valid PLATOON_UPDATE arrives is an open point of UC-01.

## 5. Connection failures

- If the lead connection is lost, the follower continues local safe-distance control. An unresolved operation requires reconciliation after communication returns. A physically departed truck remains outside.
- If the predecessor connection is lost, the follower uses local sensors while attempting to restore the connection.
- After a predecessor change, the follower starts a new status session in WaitingForStatus and rejects status messages from the old predecessor. The controller restarts in Recovery with validCount = 0.
- Invalid, stale, duplicate or out-of-order messages must not update accepted data, reset a watchdog or change the recovery count.

## 6. UC-02 timing and outcomes

- Measure report age from timestamp_ms at each decision. Use T_distance_max for age and T_distance_timeout for silence (NFR-05). Start the silence watchdog on the last valid receipt or the start of monitoring if no report exists. Flag at the deadline. Recovery requires N_recovery consecutive valid reports. It does not restart a suspended departure.
- PROCEED and HOLD are never retried. A permission expires at valid_until_ms even if HOLD is lost. No further grant without a matching result. A missing step result is bounded by T_leave_manoeuvre. After CLEAR stop expecting D to measure P and supervise the remaining pair instead.
- Before approval reject missing evidence. After approval suspend an unresolved departure under protocol §5.5. After removal keep missing or rejected configuration confirmations pending. NOT_CONFIRMED ends automatic retries, preserving the operation for reconciliation.
- Select T_distance_period and communication delay so valid samples can arrive before both limits and leave enough time to use a step grant. Validate these bounds in simulation before assigning numerical values.

## 7. Emergency braking and communication failures

Emergency braking (UC04) uses only local sensors, so none of the timeouts above starts, delays or ends it.

- It works in the same way while V2V communication is available, delayed or lost. A missing or stale VEHICLE_STATUS never prevents it.
- An active brakeRequest has priority over the local-sensor fallback and over normal distance control.
- A missing, invalid or newly valid VEHICLE_STATUS does not end an active emergency. The driving communication keeps receiving, checking and storing VEHICLE_STATUS as usual.
- Braking ends only when the release conditions are confirmed with valid local sensor data. After that the follower goes to Recovery with validCount = 0 and uses timeGapFallback until N_recovery consecutive valid messages have been received. If there is no valid VEHICLE_STATUS, it changes to CommunicationFallback.
- A truck that brakes in an emergency continues to send its periodic messages. Open join or leave operations keep their own timeouts.

The time limit for emergency braking, Temergency, is a requirement on the local safety function (NFR-07) and not a communication timeout. Its value is to be agreed.
