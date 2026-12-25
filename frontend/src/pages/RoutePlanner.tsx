import { useState } from 'react';
import { useApp, useData } from '../hooks';
import { api } from '../services/api';
import { RouteResult, Road } from '../types';
import { Field, Panel, Table, useNum } from '../components/ui';
import { CityMap } from '../maps/CityMap';

export default function RoutePlanner() {
  const { run } = useApp();
  const from = useNum('0'), to = useNum('99');
  const roads = useData<Road[]>('/roads');
  const [result, setResult] = useState<RouteResult[]>([]);
  const [shown, setShown] = useState<number[]>([]);
  const [next, setNext] = useState<'from' | 'to'>('from');
  const [stale, setStale] = useState('');
  const key = JSON.stringify(roads.data?.map(r => [r.closed, r.minutes]));
  const calculate = (path = '') => run(() => api<RouteResult | RouteResult[]>('/route' + path, 'POST', { from: from.value, to: to.value })).then(r => {
    if (!r) return;
    const list = Array.isArray(r) ? r : [r];
    setResult(list); setStale(key); setShown(list[0].found ? list[0].path : []);
  });
  const pick = (id: number) => { (next === 'from' ? from : to).set(id); setNext(next === 'from' ? 'to' : 'from'); setResult([]); setShown([]); };
  const changed = result.length > 0 && stale !== key;
  return (
    <>
      <Panel title="Compare Dijkstra and A*">
        <div className="row">
          <Field label="Source"><input min="0" {...from.bind} /></Field>
          <Field label="Destination"><input min="0" {...to.bind} /></Field>
          <button className="primary" onClick={() => calculate()}>Compare both</button>
          <button onClick={() => calculate('/dijkstra')}>Dijkstra only</button>
          <button onClick={() => calculate('/astar')}>A* only</button>
          <span className="note">Or click two junctions on the map.</span>
        </div>
        {changed && <p className="note bad">Road conditions changed since this result. Calculate again.</p>}
        {result.length > 0 && !result[0].found && <p className="note bad">The destination is unreachable with the current closures and one-way roads.</p>}
        {result.length > 0 && <Table head={['Algorithm', 'Travel time', 'Distance', 'Nodes explored', 'Execution (mean of 20)', 'Path']} empty=""
          rows={result.map(r => [r.algorithm, r.found ? `${r.minutes.toFixed(2)} min` : 'Unreachable', r.found ? `${r.km.toFixed(2)} km` : '', r.explored, `${r.ms.toFixed(4)} ms`, r.path.join(' → ')])} />}
      </Panel>
      <Panel><CityMap path={shown} selected={[from.value ?? -1, to.value ?? -1]} onJunction={pick} tall /></Panel>
    </>
  );
}
