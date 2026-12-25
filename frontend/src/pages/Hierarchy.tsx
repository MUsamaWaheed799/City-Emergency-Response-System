import { useState } from 'react';
import { useApp, useData } from '../hooks';
import { api } from '../services/api';
import { Area } from '../types';
import { Field, Panel, State, useNum } from '../components/ui';

function Node({ area, depth }: { area: Area; depth: number }) {
  const [open, setOpen] = useState(depth < 1);
  const label = <><b>{area.name}</b> <span className="note">{area.kind}</span>{area.active > 0 && <span className="badge">{area.active} active</span>}</>;
  if (!area.children.length) return <li className="leaf">{label}</li>;
  return (
    <li>
      <button className="twist" aria-expanded={open} onClick={() => setOpen(!open)}>{open ? '▾' : '▸'} {label}</button>
      {open && <ul>{area.children.map(c => <Node key={c.name} area={c} depth={depth + 1} />)}</ul>}
    </li>
  );
}
export default function Hierarchy() {
  const { run } = useApp();
  const { data, error } = useData<{ nodes: number; root: Area }>('/hierarchy');
  const [name, setName] = useState(''), [parent, setParent] = useState('City'), [child, setChild] = useState(''), [sector, setSector] = useState(''), [report, setReport] = useState('');
  const junction = useNum('');
  if (!data) return <State error={error} loading />;
  const zones = data.root.children, sectors = zones.flatMap(z => z.children);
  return (
    <div className="grid2">
      <Panel title={`City tree, ${data.nodes} nodes`}><ul className="tree"><Node area={data.root} depth={0} /></ul></Panel>
      <div>
        <Panel title="Report for any area">
          <div className="row">
            <Field label="Exact name (City, zone, sector, junction)"><input value={name} onChange={e => setName(e.target.value)} placeholder="North-East 2" /></Field>
            <button onClick={() => { setReport(''); run(() => api<{ name: string; kind: string; nodes: number; active: number }>(`/hierarchy/search?name=${encodeURIComponent(name)}`))
              .then(r => r && setReport(`${r.name} (${r.kind}): ${r.active} active incidents, ${r.nodes} nodes in this subtree.`)); }}>Search</button>
          </div>
          {report && <p className="note">{report}</p>}
        </Panel>
        <Panel title="Add a zone or sector">
          <div className="row">
            <Field label="Under"><select value={parent} onChange={e => setParent(e.target.value)}><option>City</option>{zones.map(z => <option key={z.name}>{z.name}</option>)}</select></Field>
            <Field label="New name"><input maxLength={40} value={child} onChange={e => setChild(e.target.value)} /></Field>
            <button onClick={() => run(() => api('/hierarchy', 'POST', { parent, name: child }), 'Area added').then(r => r && setChild(''))}>Add area</button>
          </div>
        </Panel>
        <Panel title="Move a junction to another sector">
          <div className="row">
            <Field label="Junction"><input min="0" {...junction.bind} /></Field>
            <Field label="Sector"><select value={sector} onChange={e => setSector(e.target.value)}><option value="">Choose</option>{sectors.map(s => <option key={s.name}>{s.name}</option>)}</select></Field>
            <button disabled={!sector || junction.value === null} onClick={() => run(() => api('/hierarchy/move', 'POST', { junction: junction.value, sector }), 'Junction moved')}>Move</button>
          </div>
        </Panel>
      </div>
    </div>
  );
}
