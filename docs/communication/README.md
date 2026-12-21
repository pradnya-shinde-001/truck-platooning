# DPS Task 1 – Communication Protocol

Task 1 of the DPS project description: identify which data / signals / events are required for the interaction and communication between the trucks, specify an appropriate protocol, and use state machines for the model-based specification.

Scope: UC-01 Joining a Platoon, UC-02 Leaving a Platoon, UC-03 Maintaining a Safe Distance (communication failure is an exceptional behaviour of UC-03). The platoon exists at start; platoon creation and leader election are out of scope.

## Documents

| Task 1 part | Document |
|---|---|
| Data, signals and events | [v2v-data-signals-events.md](v2v-data-signals-events.md) |
| Architecture, assumptions, join / leave protocol steps | [v2v-communication-architecture.md](v2v-communication-architecture.md) |
| Message catalogue, envelope, payloads, JSON examples | [v2v-message-structure.md](v2v-message-structure.md) |
| Validation, duplicates, ordering, membership version | [message-validation-and-ordering.md](message-validation-and-ordering.md) |
| Timing parameters, timeouts, recovery, clocks | [communication-timeout-and-failure-detection.md](communication-timeout-and-failure-detection.md) |
| State machines, traceability, open points | [communication-state-machines.md](communication-state-machines.md) |

State-machine diagrams (docs/diagrams/design/state-machines/):

- [stm_LeadTruckMembershipCommunication](../diagrams/design/state-machines/stm_LeadTruckMembershipCommunication.png)
- [stm_FollowerMembershipCommunication](../diagrams/design/state-machines/stm_FollowerMembershipCommunication.png)
- [stm_FollowerDrivingCommunication](../diagrams/design/state-machines/stm_FollowerDrivingCommunication.png)

Sequence diagrams are to be drawn from this protocol (message order: v2v-communication-architecture.md section 5; messages and fields: v2v-message-structure.md; acknowledgements and retransmission: message-validation-and-ordering.md).

## Questions answered

| Question | Answered in |
|---|---|
| Which data, signals and events are needed? | v2v-data-signals-events.md, sections 1–3 |
| How is the protocol specified? | v2v-communication-architecture.md §5, v2v-message-structure.md, message-validation-and-ordering.md |
| How are communication behaviours represented? | communication-state-machines.md (sequence diagrams to be drawn from this protocol) |
| Which information is kept locally, which is exchanged? | v2v-data-signals-events.md, sections 3–4; v2v-communication-architecture.md §3.4 |
| How far does the solution depend on other trucks? | v2v-data-signals-events.md, section 5 |
| Delayed, missing, duplicated, out-of-order messages? | message-validation-and-ordering.md, sections 4–6 |
| Timeouts and clocks | communication-timeout-and-failure-detection.md, sections 2 and 7 |

## Timing

All timing values are configurable simulation parameters, not validated safety limits. See communication-timeout-and-failure-detection.md, section 2.
