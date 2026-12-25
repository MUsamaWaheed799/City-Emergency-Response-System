import { useState } from 'react';
import { useApp } from '../hooks';
import { api } from '../services/api';
import { Panel, Table } from '../components/ui';
import { CityMap } from '../maps/CityMap';

interface Mst { algorithm: string; roads: number[]; totalKm: number; edges: number; components: number; ms: number }
export default function Radio() {
  const { run } = useApp();
  const [results, setResults] = useState<Mst[]>([]);
  const [shown, setShown] = useState<Mst>();
  const build = (kind: 'prim' | 'kruskal') => run(() => api<Mst>(`/mst/${kind}`, 'POST')).then(r => {
    if (!r) return;
    setShown(r); setResults(old => [...old.filter(x => x.algorithm !== r.algorithm), r]);
  });
  return (
    <>
      <Panel title="Minimum-cost backup radio network">
        <p>Each road corridor is a possible undirected radio link; its cost is its length in km. Road closures do not affect radio.</p>
        <div className="row"><button className="primary" onClick={() => build('prim')}>Run Prim</button><button className="primary" onClick={() => build('kruskal')}>Run Kruskal</button></div>
        {results.length > 0 && <Table head={['Algorithm', 'Total cost', 'Links selected', 'Components', 'Execution', '']} empty=""
          rows={results.map(r => [r.algorithm, `${r.totalKm.toFixed(3)} km`, r.edges, r.components, `${r.ms.toFixed(4)} ms`, <button onClick={() => setShown(r)}>Show on map</button>])} />}
        {shown && <details><summary>Selected road IDs ({shown.algorithm})</summary><p className="note wrap">{shown.roads.join(', ')}</p></details>}
      </Panel>
      <Panel><CityMap tree={shown?.roads} tall /></Panel>
    </>
  );
}
