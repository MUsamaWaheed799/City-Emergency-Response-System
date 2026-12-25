import { useState } from 'react';
import { useApp, useData } from '../hooks';
import { api } from '../services/api';
import { Field, Panel } from '../components/ui';
import { tiles } from '../maps/adapter';

export default function Settings() {
  const { run } = useApp();
  const health = useData<{ ok: boolean; clockOffsetMinutes: number }>('/health');
  const [size, setSize] = useState(100);
  return (
    <div className="grid2">
      <Panel title="Reset sample data">
        <p>Replaces all incidents, ambulances, road changes and hierarchy edits with a new sample city.</p>
        <div className="row">
          <Field label="City size"><select value={size} onChange={e => setSize(Number(e.target.value))}><option value={100}>100 junctions</option><option value={1000}>1,000 junctions</option><option value={10000}>10,000 junctions (slow to draw)</option></select></Field>
          <button className="danger" onClick={() => confirm('Delete all saved records and reset?') && run(() => api('/reset', 'POST', { confirm: 'RESET', junctions: size }), 'Sample city restored')}>Reset data</button>
        </div>
      </Panel>
      <Panel title="Connection">
        <p>C++ backend: {health.error ? <span className="note bad">{health.error}</span> : health.data ? 'connected' : 'checking…'}</p>
        <p className="note wrap">Map tiles: {tiles.url}</p>
        <p className="note">Data is saved by the backend after every change.</p>
      </Panel>
    </div>
  );
}
