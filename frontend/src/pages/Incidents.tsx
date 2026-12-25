import { FormEvent, useState } from 'react';
import { useApp, useData } from '../hooks';
import { api } from '../services/api';
import { Avl, Incident } from '../types';
import { Field, Panel, Sev, State, Table, time, useNum } from '../components/ui';
import { BinaryTree, BNode } from '../components/TreeView';

export default function Incidents() {
  const { run } = useApp();
  const [range, setRange] = useState('');
  const list = useData<Incident[]>('/incidents' + range);
  const avl = useData<Avl>('/avl');
  const [type, setType] = useState('Medical'), [desc, setDesc] = useState(''), [severity, setSeverity] = useState(3);
  const id = useNum(''), junction = useNum(''), find = useNum(''), lo = useNum(''), hi = useNum(''), burst = useNum('5');
  const [editing, setEditing] = useState<number | null>(null);
  const [found, setFound] = useState<Incident>();

  const clear = () => { setEditing(null); id.set(''); junction.set(''); setDesc(''); };
  const save = (e: FormEvent) => {
    e.preventDefault();
    const body = { type, description: desc, severity, junction: junction.value, ...(id.value !== null && { id: id.value }) };
    run(() => api<Incident>(editing === null ? '/incidents' : `/incidents/${editing}`, editing === null ? 'POST' : 'PUT', body),
      i => `Incident ${i.id} saved`).then(r => r && clear());
  };
  const edit = (i: Incident) => { setEditing(i.id); id.set(i.id); setType(i.type); setDesc(i.description); setSeverity(i.severity); junction.set(i.junction); window.scrollTo(0, 0); };

  const exportCsv = () => {       // the rows currently listed, as returned by the backend
    const cell = (v: unknown) => { const t = String(v); return `"${(/^[=+\-@]/.test(t) ? `'${t}` : t).replace(/"/g, '""')}"`; };   // no spreadsheet formulas
    const rows = [['ID', 'Severity', 'Type', 'Junction', 'Status', 'Ambulance', 'Description'],
      ...(list.data ?? []).map(i => [i.id, i.severity, i.type, i.junction, i.status, i.ambulance < 0 ? '' : i.ambulance, i.description])];
    const a = document.createElement('a');
    a.href = URL.createObjectURL(new Blob([rows.map(r => r.map(cell).join(',')).join('\r\n')], { type: 'text/csv' }));
    a.download = 'incidents.csv'; a.click(); URL.revokeObjectURL(a.href);
  };

  let tree: BNode | null = null;
  if (avl.data?.nodes.length) {
    const byId = new Map(avl.data.nodes.map(n => [n.id, n]));
    const make = (k: number): BNode | null => { const n = byId.get(k); return n ? { id: n.id, title: `height ${n.height}, balance ${n.balance}`, left: make(n.left), right: make(n.right) } : null; };
    tree = make(avl.data.nodes[0].id);
  }
  return (
    <>
      <Panel title={editing === null ? 'Record a call' : `Edit incident ${editing}`}>
        <form className="row" onSubmit={save}>
          <Field label="ID (blank = automatic)"><input min="1" {...id.bind} disabled={editing !== null} /></Field>
          <Field label="Type"><select value={type} onChange={e => setType(e.target.value)}>{['Medical', 'Road accident', 'Fire'].map(t => <option key={t}>{t}</option>)}</select></Field>
          <Field label="Severity"><select value={severity} onChange={e => setSeverity(Number(e.target.value))}>{['1 Minor', '2 Low', '3 Serious', '4 Severe', '5 Critical'].map((t, i) => <option key={t} value={i + 1}>{t}</option>)}</select></Field>
          <Field label="Junction"><input required min="0" {...junction.bind} /></Field>
          <Field label="Description"><input maxLength={300} value={desc} onChange={e => setDesc(e.target.value)} /></Field>
          <button className="primary">{editing === null ? 'Add incident' : 'Save changes'}</button>
          {editing !== null && <button type="button" onClick={clear}>Cancel</button>}
        </form>
        <div className="row">
          <Field label="Simultaneous calls"><input min="1" max="50" {...burst.bind} /></Field>
          <button onClick={() => run(() => api('/incidents/burst', 'POST', { count: burst.value }), 'Calls received')}>Simulate calls</button>
        </div>
      </Panel>
      <Panel title="Incident records">
        <div className="row">
          <Field label="Search by ID"><input {...find.bind} /></Field>
          <button disabled={find.value === null} onClick={() => { setFound(undefined); run(() => api<Incident>(`/incidents/${find.value}`)).then(setFound); }}>Search</button>
          <Field label="From ID"><input {...lo.bind} /></Field><Field label="To ID"><input {...hi.bind} /></Field>
          <button onClick={() => { const q = new URLSearchParams(); if (lo.value !== null) q.set('from', String(lo.value)); if (hi.value !== null) q.set('to', String(hi.value)); setRange(q.size ? `?${q}` : ''); }}>List range</button>
          {range && <button onClick={() => { setRange(''); lo.set(''); hi.set(''); }}>Show all</button>}
          <button disabled={!list.data?.length} onClick={exportCsv}>Export CSV</button>
        </div>
        {found && <p className="note">Found incident {found.id}: {found.type}, severity {found.severity}, junction {found.junction}, {found.status}. {found.description}</p>}
        <State error={list.error} loading={!list.data} />
        <Table head={['ID', 'Severity', 'Type', 'Junction', 'Status', 'Ambulance', 'Waited', 'Reported', 'Description', 'Actions']} empty="No incidents in this range."
          rows={(list.data ?? []).map(i => [i.id, <Sev n={i.severity} />, i.type, i.junction, i.status, i.ambulance < 0 ? 'None' : i.ambulance, `${i.waitingMinutes} min`, time(i.created), i.description,
            <div className="row tight">
              {i.status !== 'Completed' && <button onClick={() => edit(i)}>Edit</button>}
              {i.status === 'Pending' && <button onClick={() => run(() => api<{ ambulance: number }>('/dispatch', 'POST', { incidentId: i.id }), r => `Ambulance ${r.ambulance} dispatched`)}>Dispatch</button>}
              {i.status === 'Dispatched' && <button onClick={() => run(() => api(`/incidents/${i.id}/complete`, 'POST'), 'Incident completed')}>Complete</button>}
              <button className="danger" onClick={() => confirm(`Delete incident ${i.id}?`) && run(() => api(`/incidents/${i.id}`, 'DELETE'), 'Incident deleted')}>Delete</button>
            </div>])} />
      </Panel>
      <Panel title="AVL tree that stores the records">
        {avl.data && <p className="note">{avl.data.size} nodes, height {avl.data.height}, {avl.data.rotations} rotations since start. Hover a node for its balance.</p>}
        {avl.data && avl.data.size > 127 ? <p className="note">The drawing is hidden above 127 nodes.</p> : <BinaryTree root={tree} />}
      </Panel>
    </>
  );
}
