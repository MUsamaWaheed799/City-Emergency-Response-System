import { FormEvent, useState } from 'react';
import { useApp, useData } from '../hooks';
import { api } from '../services/api';
import { Ambulance, Incident } from '../types';
import { Field, Panel, State, Table, useNum } from '../components/ui';

export default function Ambulances() {
  const { run } = useApp();
  const list = useData<Ambulance[]>('/ambulances');
  const incidents = useData<Incident[]>('/incidents');
  const id = useNum(''), at = useNum(''), target = useNum(''), aid = useNum(''), iid = useNum('');
  const [callsign, setCallsign] = useState('');
  const [nearest, setNearest] = useState<{ ambulance: number; minutes: number; route: number[] }[]>();
  const move = useNum('');
  const add = (e: FormEvent) => { e.preventDefault(); run(() => api('/ambulances', 'POST', { id: id.value, junction: at.value, callsign }), 'Ambulance added'); };
  const update = (a: Ambulance, junction: number, onDuty: boolean) => run(() => api(`/ambulances/${a.id}`, 'PUT', { junction, onDuty }), 'Ambulance updated');
  return (
    <>
      <Panel title="Fleet">
        <State error={list.error} loading={!list.data} />
        <div className="row"><Field label="Junction for “Move here”"><input min="0" {...move.bind} /></Field></div>
        <Table head={['ID', 'Call sign', 'Junction', 'Status', 'Incident', 'Destination', 'Travel time', 'Route', 'Actions']} empty="No ambulances. Add one below."
          rows={(list.data ?? []).map(a => [a.id, a.callsign, a.junction, a.status, a.incident < 0 ? 'None' : a.incident, a.destination < 0 ? 'None' : a.destination,
            a.incident < 0 ? '' : `${a.route.minutes.toFixed(1)} min`, a.route.path.join(' → '),
            <div className="row tight">
              <button disabled={a.incident >= 0 || move.value === null} onClick={() => update(a, move.value!, a.onDuty)}>Move here</button>
              <button disabled={a.incident >= 0} onClick={() => update(a, a.junction, !a.onDuty)}>{a.onDuty ? 'Mark busy' : 'Mark available'}</button>
              {a.incident >= 0 && <button onClick={() => run(() => api(`/incidents/${a.incident}/complete`, 'POST'), 'Incident completed')}>Complete call</button>}
              <button className="danger" disabled={a.incident >= 0} onClick={() => confirm(`Remove ambulance ${a.id}?`) && run(() => api(`/ambulances/${a.id}`, 'DELETE'), 'Ambulance removed')}>Remove</button>
            </div>])} />
      </Panel>
      <div className="grid2">
        <Panel title="Add an ambulance">
          <form className="row" onSubmit={add}>
            <Field label="ID"><input required min="1" {...id.bind} /></Field>
            <Field label="Junction"><input required min="0" {...at.bind} /></Field>
            <Field label="Call sign"><input required maxLength={40} value={callsign} onChange={e => setCallsign(e.target.value)} /></Field>
            <button className="primary">Add ambulance</button>
          </form>
        </Panel>
        <Panel title="Assign by hand">
          <div className="row">
            <Field label="Ambulance"><select value={aid.bind.value} onChange={aid.bind.onChange}><option value="">Choose</option>{(list.data ?? []).filter(a => a.available).map(a => <option key={a.id} value={a.id}>{a.callsign}</option>)}</select></Field>
            <Field label="Pending incident"><select value={iid.bind.value} onChange={iid.bind.onChange}><option value="">Choose</option>{(incidents.data ?? []).filter(i => i.status === 'Pending').map(i => <option key={i.id} value={i.id}>{`#${i.id}, severity ${i.severity}`}</option>)}</select></Field>
            <button disabled={aid.value === null || iid.value === null} onClick={() => run(() => api('/assign', 'POST', { ambulanceId: aid.value, incidentId: iid.value }), 'Assigned')}>Assign</button>
          </div>
        </Panel>
      </div>
      <Panel title="Nearest available ambulance">
        <div className="row">
          <Field label="To junction"><input min="0" {...target.bind} /></Field>
          <button disabled={target.value === null} onClick={() => run(() => api<{ ambulance: number; minutes: number; route: number[] }[]>(`/ambulances/nearest?junction=${target.value}`)).then(setNearest)}>Find nearest</button>
        </div>
        {nearest && <Table head={['Rank', 'Ambulance', 'Travel time', 'Shortest route']} empty="No available ambulance can reach that junction."
          rows={nearest.map((n, i) => [i + 1, n.ambulance, `${n.minutes.toFixed(1)} min`, n.route.join(' → ')])} />}
      </Panel>
    </>
  );
}
