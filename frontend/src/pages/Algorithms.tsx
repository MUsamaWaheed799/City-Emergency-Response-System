import { useState } from 'react';
import { useApp } from '../hooks';
import { api } from '../services/api';
import { Field, Panel, useNum } from '../components/ui';
import { CityMap } from '../maps/CityMap';

const palette = ['#2a9d8f', '#e76f51', '#8338ec', '#ffb703', '#3a86ff', '#ff006e', '#6a994e', '#9c6644'];
export default function Algorithms() {
  const { run } = useApp();
  const start = useNum('0');
  const [colors, setColors] = useState<Map<number, string>>();
  const [text, setText] = useState<string[]>([]);
  const traverse = (kind: 'bfs' | 'dfs') => run(() => api<{ order: number[]; unreachable: number[]; ms: number }>(`/graph/${kind}`, 'POST', { start: start.value })).then(r => {
    if (!r) return;
    setColors(new Map([...r.order.map(i => [i, '#2a9d8f'] as [number, string]), ...r.unreachable.map(i => [i, '#e5383b'] as [number, string])]));
    setText([`${kind.toUpperCase()} from ${start.value}: ${r.order.length} reachable in ${r.ms.toFixed(4)} ms. Teal is reachable, red is not.`,
      `Visit order: ${r.order.join(', ')}`, r.unreachable.length ? `Unreachable: ${r.unreachable.join(', ')}` : 'Every junction is reachable.']);
  });
  const scc = () => run(() => api<{ components: number[][]; ms: number }>('/graph/scc', 'POST')).then(r => {
    if (!r) return;
    setColors(new Map(r.components.flatMap((c, k) => c.map(i => [i, palette[k % palette.length]] as [number, string]))));
    setText([`${r.components.length} strongly connected component(s) found by Tarjan in ${r.ms.toFixed(4)} ms.`,
      ...r.components.map((c, k) => `Component ${k + 1} (${c.length}): ${c.join(', ')}`)]);
  });
  return (
    <>
      <Panel title="Reachability and connectivity">
        <div className="row">
          <Field label="Start junction"><input min="0" {...start.bind} /></Field>
          <button onClick={() => traverse('bfs')}>Run BFS</button><button onClick={() => traverse('dfs')}>Run DFS</button>
          <button onClick={scc}>Find strongly connected components</button>
          {colors && <button onClick={() => { setColors(undefined); setText([]); }}>Clear</button>}
        </div>
        {text.map((t, i) => <p key={i} className="note wrap">{t}</p>)}
      </Panel>
      <Panel><CityMap colors={colors} onJunction={start.set} tall /></Panel>
    </>
  );
}
