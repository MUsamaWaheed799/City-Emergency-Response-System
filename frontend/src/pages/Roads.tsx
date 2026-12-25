import { useState } from 'react';
import { useApp, useData } from '../hooks';
import { api } from '../services/api';
import { Road, RouteChange } from '../types';
import { Field, Panel, State, Table, useNum } from '../components/ui';
import { CityMap } from '../maps/CityMap';

export default function Roads() {
  const { run, notify } = useApp();
  const { data, error } = useData<Road[]>('/roads');
  const [picked, setPicked] = useState<number | null>(null);
  const [changes, setChanges] = useState<RouteChange[]>();
  const junction = useNum(''), minutes = useNum('');
  const road = data?.find(r => r.id === picked);
  const update = (r: Road, body: object) => run(() => api<{ affected: RouteChange[] }>(`/roads/${r.id}`, 'POST', body), 'Road updated, active routes recalculated')
    .then(res => { if (!res) return; setChanges(res.affected); if (res.affected.some(c => c.outcome.includes('unreachable'))) notify('A destination became unreachable. See the route changes.', true); });
  const rows = (data ?? []).filter(r => junction.value === null ? r.closed || r.traffic > 0 || r.id === picked : r.from === junction.value || r.to === junction.value);
  return (
    <>
      <Panel title="Change a road">
        <State error={error} loading={!data} />
        <div className="row">
          <Field label="Road ID"><input type="number" min="0" value={picked ?? ''} onChange={e => { setPicked(e.target.value === '' ? null : Number(e.target.value)); minutes.set(''); }} /></Field>
          {road ? <>
            <span className="note">{road.from} {road.oneWay ? '→' : '↔'} {road.to}, {road.minutes.toFixed(2)} min{road.closed ? ', closed' : ''}</span>
            <button className={road.closed ? '' : 'danger'} onClick={() => update(road, { closed: !road.closed })}>{road.closed ? 'Reopen road' : 'Close road'}</button>
            <Field label="Traffic"><select value={road.traffic} onChange={e => update(road, { traffic: Number(e.target.value) })}><option value={0}>Light (×1)</option><option value={1}>Moderate (×1.5)</option><option value={2}>Heavy (×2.5)</option></select></Field>
            <Field label={`Base travel time, now ${road.baseMinutes.toFixed(2)} min`}><input min="0.01" step="0.1" {...minutes.bind} /></Field>
            <button disabled={minutes.value === null} onClick={() => update(road, { baseMinutes: minutes.value })}>Set time</button>
          </> : <span className="note">Click a road on the map or enter its ID.</span>}
        </div>
        {changes && <Table head={['Ambulance', 'Incident', 'Result', 'New time']} empty="No active dispatch route was affected."
          rows={changes.map(c => [c.ambulance, c.incident, c.outcome, c.minutes ? `${c.minutes.toFixed(1)} min` : ''])} />}
      </Panel>
      <Panel><CityMap onRoad={setPicked} /></Panel>
      <Panel title="Road list">
        <div className="row"><Field label="Roads at junction (blank: closed or congested)"><input min="0" {...junction.bind} /></Field></div>
        <Table head={['Road', 'From', 'To', 'Direction', 'Distance', 'Time', 'Condition', '']} empty="No matching roads."
          rows={rows.map(r => [r.id, r.from, r.to, r.oneWay ? 'One-way' : 'Two-way', `${r.km.toFixed(2)} km`, `${r.minutes.toFixed(2)} min`,
            r.closed ? 'Closed' : ['Light', 'Moderate', 'Heavy'][r.traffic], <button onClick={() => { setPicked(r.id); window.scrollTo(0, 0); }}>Select</button>])} />
      </Panel>
    </>
  );
}
