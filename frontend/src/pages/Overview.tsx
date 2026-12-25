import { Bar, BarChart, CartesianGrid, Cell, ResponsiveContainer, Tooltip, XAxis, YAxis } from 'recharts';
import { useData } from '../hooks';
import { Dashboard } from '../types';
import { Panel, State, Table, time } from '../components/ui';

const colors = ['#5c7ea8', '#4f9d9a', '#e0a526', '#ee7b2f', '#e5484d'];
export const tooltip = { background: '#0f1c30', border: '1px solid #2b4063', color: '#e8eef8' };

export default function Overview() {
  const { data: d, error } = useData<Dashboard>('/dashboard');
  if (!d) return <State error={error} loading />;
  const stats: [string, string | number, string?][] = [
    ['Critical incidents', d.criticalIncidents, d.criticalIncidents ? 'alert' : ''], ['Active incidents', d.activeIncidents],
    ['Available ambulances', d.availableAmbulances], ['Busy ambulances', d.busyAmbulances], ['Closed roads', d.closedRoads],
    ['Average dispatch time', d.averageDispatchMinutes === null ? 'None yet' : `${d.averageDispatchMinutes.toFixed(1)} min`],
    ['Junctions', d.junctions], ['Roads', d.roads],
  ];
  const chart = (title: string, rows: { name: string; count: number }[]) => (
    <Panel title={title}>
      <ResponsiveContainer height={230}>
        <BarChart data={rows}>
          <CartesianGrid stroke="#243654" vertical={false} /><XAxis dataKey="name" stroke="#9db0cc" /><YAxis allowDecimals={false} stroke="#9db0cc" width={30} />
          <Tooltip contentStyle={tooltip} cursor={{ fill: '#ffffff10' }} />
          <Bar dataKey="count">{rows.map((_, i) => <Cell key={i} fill={colors[rows.length === 5 ? i : i * 2]} />)}</Bar>
        </BarChart>
      </ResponsiveContainer>
    </Panel>
  );
  return (
    <>
      <State error={error} loading={false} />
      <dl className="stats">{stats.map(([k, v, c]) => <div key={k} className={c}><dt>{k}</dt><dd>{v}</dd></div>)}</dl>
      <div className="grid2">
        {chart('Active incidents by severity', d.bySeverity.map((count, i) => ({ name: `${i + 1}`, count })))}
        {chart('All incidents by status', ['Pending', 'Dispatched', 'Completed'].map((name, i) => ({ name, count: d.byStatus[i] })))}
      </div>
      <Panel title="Recent activity"><Table head={['Time', 'Kind', 'What happened']} rows={d.events.map(e => [time(e.time), e.kind, e.text])} empty="No activity yet." /></Panel>
    </>
  );
}
