export interface Junction { id: number; lat: number; lng: number }
export interface Road { id: number; from: number; to: number; oneWay: boolean; km: number; baseMinutes: number; minutes: number; traffic: number; closed: boolean }
export interface Route { found: boolean; path: number[]; minutes: number; km: number; explored: number }
export interface RouteResult extends Route { algorithm: string; ms: number; runs: number }
export interface Incident { id: number; type: string; description: string; severity: number; junction: number; created: number; waitingMinutes: number; status: 'Pending' | 'Dispatched' | 'Completed'; ambulance: number }
export interface Ambulance { id: number; callsign: string; junction: number; onDuty: boolean; available: boolean; status: string; incident: number; destination: number; route: Route }
export interface EventItem { time: number; kind: string; text: string }
export interface Dashboard { junctions: number; roads: number; activeIncidents: number; availableAmbulances: number; busyAmbulances: number; criticalIncidents: number; closedRoads: number; averageDispatchMinutes: number | null; bySeverity: number[]; byStatus: number[]; events: EventItem[] }
export interface QueueEntry { id: number; severity: number; score: number; waitingMinutes: number; type: string }
export interface Queue { heap: QueueEntry[]; order: QueueEntry[]; clockOffsetMinutes: number }
export interface AvlNode { id: number; height: number; balance: number; left: number; right: number }
export interface Avl { size: number; height: number; rotations: number; nodes: AvlNode[] }
export interface Area { name: string; kind: string; junction: number; active: number; children: Area[] }
export interface Measurement { junctions: number; roads: number; operation: string; runs: number; meanMs: number; minMs: number; maxMs: number }
export interface Performance { status: 'pending' | 'complete'; results: Measurement[] }
export interface RouteChange { ambulance: number; incident: number; outcome: string; minutes: number }
