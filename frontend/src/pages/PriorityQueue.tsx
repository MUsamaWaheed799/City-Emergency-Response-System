import { useApp, useData } from '../hooks';
import { api } from '../services/api';
import { Queue } from '../types';
import { Field, Panel, Sev, State, Table, useNum } from '../components/ui';
import { BinaryTree, BNode } from '../components/TreeView';

export default function PriorityQueue() {
  const { run } = useApp();
  const { data: q, error } = useData<Queue>('/queue');
  const minutes = useNum('30');
  if (!q) return <State error={error} loading />;
  const make = (i: number): BNode | null => {
    const e = q.heap[i];
    return e ? { id: e.id, title: `score ${e.score}`, tone: `node s${e.severity}`, left: make(2 * i + 1), right: make(2 * i + 2) } : null;
  };
  return (
    <>
      <Panel title="Who is served next">
        <p>Score = 100 × severity + 5 × minutes waiting. Twenty minutes of waiting equals one severity level, so a call that arrives over 80 minutes later can never overtake an earlier one.</p>
        <div className="row">
          <button className="primary" onClick={() => run(() => api<{ incident: number; ambulance: number; decisionMs: number }>('/dispatch', 'POST'),
            r => `Incident ${r.incident} assigned to ambulance ${r.ambulance} in ${r.decisionMs.toFixed(3)} ms`)}>Dispatch highest priority</button>
          <button onClick={() => run(() => api<{ dispatched: unknown[] }>('/dispatch/all', 'POST'), r => `${r.dispatched.length} incidents dispatched`)}>Dispatch all possible</button>
          <Field label="Advance demo clock (minutes)"><input min="1" max="1440" {...minutes.bind} /></Field>
          <button onClick={() => run(() => api('/queue/advance', 'POST', { minutes: minutes.value }), 'Clock advanced, scores aged')}>Age the queue</button>
          {q.clockOffsetMinutes > 0 && <span className="note">Demo clock is {q.clockOffsetMinutes} min ahead</span>}
        </div>
        <Table head={['Order', 'Incident', 'Type', 'Severity', 'Waiting', 'Score']} empty="No pending incidents. Record a call to fill the queue."
          rows={q.order.map((e, i) => [i + 1, e.id, e.type, <Sev n={e.severity} />, `${e.waitingMinutes} min`, e.score])} />
      </Panel>
      <Panel title="Binary max-heap as it sits in memory">
        <BinaryTree root={make(0)} />
        {q.heap.length > 0 && <p className="note">Array: {q.heap.map((e, i) => `[${i}] #${e.id}:${e.score}`).join('  ')}</p>}
      </Panel>
    </>
  );
}
