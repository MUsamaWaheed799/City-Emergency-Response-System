import { useState } from 'react';
import { CartesianGrid, Legend, Line, LineChart, ResponsiveContainer, Tooltip, XAxis, YAxis } from 'recharts';
import { useApp, useData } from '../hooks';
import { api } from '../services/api';
import { Performance as Perf } from '../types';
import { Panel, State, Table } from '../components/ui';
import { tooltip } from './Overview';

const groups: [string, string[]][] = [
  ['Routing and dispatch', ['Dijkstra', 'A*', 'Dispatch decision']], ['Traversal and connectivity', ['BFS', 'DFS', 'Tarjan SCC']],
  ['Spanning trees and graph creation', ['Prim MST', 'Kruskal MST', 'Graph creation']], ['Trees and heap', ['AVL insert (n records)', 'AVL search (n records)', 'Heap push + pop (n records)']],
];
export default function Performance() {
  const { run } = useApp();
  const { data, error } = useData<Perf>('/performance', 60000);
  const [busy, setBusy] = useState(false);
  const start = async () => { setBusy(true); await run(() => api('/performance/run', 'POST'), 'Benchmarks finished'); setBusy(false); };
  return (
    <>
      <Panel title="Measured on this computer">
        <div className="row"><button className="primary" disabled={busy} onClick={start}>{busy ? 'Running…' : 'Run benchmarks'}</button>
          <span className="note">100, 1,000 and 10,000 junctions, mean of 5 runs in C++.</span></div>
        <State error={error} loading={!data} />
        {data?.status === 'pending' && <p className="note">Pending: no benchmark has been run since the server started.</p>}
      </Panel>
      {data?.status === 'complete' && <>
        <div className="grid2">{groups.map(([title, ops]) => (
          <Panel key={title} title={`${title} (ms)`}>
            <ResponsiveContainer height={260}>
              <LineChart data={[100, 1000, 10000].map(n => ({ n, ...Object.fromEntries(data.results.filter(r => r.junctions === n).map(r => [r.operation, r.meanMs])) }))}>
                <CartesianGrid stroke="#243654" /><XAxis dataKey="n" stroke="#9db0cc" /><YAxis stroke="#9db0cc" /><Tooltip contentStyle={tooltip} /><Legend />
                {ops.map((o, i) => <Line key={o} dataKey={o} stroke={['#4cc9f0', '#ffb000', '#ff6b4a'][i]} strokeWidth={2} />)}
              </LineChart>
            </ResponsiveContainer>
          </Panel>))}
        </div>
        <Panel title="All measurements"><Table head={['Junctions', 'Roads', 'Operation', 'Runs', 'Mean ms', 'Min ms', 'Max ms']} empty=""
          rows={data.results.map(r => [r.junctions, r.roads, r.operation, r.runs, r.meanMs.toFixed(4), r.minMs.toFixed(4), r.maxMs.toFixed(4)])} /></Panel>
      </>}
    </>
  );
}
