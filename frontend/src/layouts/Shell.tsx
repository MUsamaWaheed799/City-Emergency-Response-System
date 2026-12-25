import { ReactNode } from 'react';
import { Activity, Ambulance, Gauge, LayoutDashboard, ListOrdered, Map, Network, Radio, Route, Settings, Siren, TrafficCone, Workflow } from 'lucide-react';

export const pages = [
  ['overview', 'Overview', LayoutDashboard], ['map', 'Live city map', Map], ['incidents', 'Incidents', Siren], ['queue', 'Priority queue', ListOrdered],
  ['ambulances', 'Ambulances', Ambulance], ['hierarchy', 'City hierarchy', Network], ['routes', 'Route planner', Route], ['algorithms', 'Graph algorithms', Workflow],
  ['roads', 'Road management', TrafficCone], ['radio', 'Radio network', Radio], ['performance', 'Performance', Gauge], ['settings', 'Settings', Settings],
] as const;

export function Shell({ page, children }: { page: string; children: ReactNode }) {
  return (
    <div className="shell">
      <nav aria-label="Main">
        <div className="brand"><Activity aria-hidden /> <div><b>CERS</b><small>City dispatch console</small></div></div>
        {pages.map(([key, label, Icon]) => (
          <a key={key} href={`#${key}`} aria-current={page === key ? 'page' : undefined} title={label}><Icon size={18} aria-hidden /><span>{label}</span></a>
        ))}
      </nav>
      <main><h1>{pages.find(p => p[0] === page)?.[1]}</h1>{children}</main>
    </div>
  );
}
