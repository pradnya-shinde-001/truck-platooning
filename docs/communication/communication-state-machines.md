# Communication State Machines

The communication behaviour is represented by three state machines. A fourth one describes the follower's longitudinal control:

| Diagram | Responsibility |
|---|---|
| stm_LeadTruckMembershipCommunication | Lead processes join/leave requests, updates the platoon configuration and waits for acknowledgements |
| stm_FollowerMembershipCommunication | Follower requests to join/leave and applies platoon updates |
| stm_FollowerDrivingCommunication | Follower receives predecessor status and handles delayed or lost driving communication |
| stm_FollowerLongitudinalController | Follower keeps a safe distance to its predecessor with local sensors and switches to local-sensor fallback while predecessor communication is lost |

## Main protocol correspondence

- After JOIN_COMPLETE, the lead sends PLATOON_UPDATE to the joining follower and the previous last follower.
- After LEAVE_COMPLETE, the lead sends PLATOON_UPDATE to every remaining follower whose predecessor or successor changed.
- Each affected follower applies the new configuration and returns PLATOON_ACK.
- MESSAGE_ACK confirms message receipt; PLATOON_ACK confirms application of the configuration.
- Driving communication is reinitialised when a follower applies a new predecessor configuration.
- The lead waits for MESSAGE_ACK after every decision, including JOIN_REJECT and LEAVE_REJECT, and retransmits by the retry policy. MESSAGE_ACK of an accept only stops the retransmission; JOIN_COMPLETE and LEAVE_COMPLETE are the separate events for the physical join or departure.
- In WaitingForPlatoonConfirmation the lead tracks PLATOON_ACK per affected follower, records a rejecting follower and its reason, resends PLATOON_UPDATE only to followers whose ack is missing and ends with CONFIRMED, REJECTED or NOT_CONFIRMED.
- The follower becomes InPlatoon only after applying a valid PLATOON_UPDATE; older or invalid updates are answered with PLATOON_ACK(REJECTED) and a reason. A physical departure is never reversed because an acknowledgement is missing.
- A predecessor change resets the driving session to WaitingForStatus. Invalid, stale, duplicate or out-of-order VEHICLE_STATUS and messages from the old predecessor are discarded without changing the watchdog or the recovery count.
- Local sensors remain available when predecessor communication is delayed or lost.
- The follower driving machine only reports the communication state (STATUS_AVAILABLE, STATUS_DELAYED, COMM_LOST, COMM_RESTORED) to the Follower Longitudinal Controller; speed and safe-distance control are in the controller state machine (stm_FollowerLongitudinalController).

stm_FollowerLongitudinalController stays separate from communication monitoring. Its predecessor status timeout corresponds to COMM_LOST, and the return from CommunicationFallback to Recovering corresponds to COMM_RESTORED after N_recovery consecutive valid messages. Sensor data is validated in Monitoring. How invalid or unavailable sensor readings are handled while following is not specified in the requirements and remains an open design assumption.

No extra message reports MembershipUnresolved to the lead: the lead already records NOT_CONFIRMED for missing PLATOON_ACK, and the joining truck notifies its own driver.

The state machines refine the Join, Leave and Maintain Safe Distance interactions. The detailed message fields and timeout behaviour are specified in communication-protocol.md and communication-timeout-and-failure-detection.md.
