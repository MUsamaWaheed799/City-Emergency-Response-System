import { useEffect, useRef, useState } from 'react';
import L from 'leaflet';
import 'leaflet/dist/leaflet.css';
import { useData } from '../hooks';
import { Ambulance, Incident, Junction, Road } from '../types';
import { State } from '../components/ui';
import { tiles } from './adapter';

interface Props {
  path?: number[];
  tree?: number[];                          // road IDs of a spanning tree
  colors?: Map<number, string>;             // junction ID -> colour (traversal and SCC results)
  onJunction?: (id: number) => void;
  onRoad?: (id: number) => void;
  selected?: number[];
  tall?: boolean;
}

// Every line and dot drawn here comes from the C++ graph. The OSM tiles are only a backdrop.
export function CityMap({ path = [], tree, colors, onJunction, onRoad, selected = [], tall }: Props) {
  const box = useRef<HTMLDivElement>(null);
  const map = useRef<L.Map>();
  const layer = useRef<L.LayerGroup>();
  const fitted = useRef(0);
  const [backdrop, setBackdrop] = useState(true);
  const tileLayer = useRef<L.TileLayer>();
  const junctions = useData<Junction[]>('/junctions');
  const roads = useData<Road[]>('/roads');
  const ambulances = useData<Ambulance[]>('/ambulances');
  const incidents = useData<Incident[]>('/incidents');
  const click = useRef({ onJunction, onRoad });
  click.current = { onJunction, onRoad };

  useEffect(() => {
    const m = L.map(box.current!, { preferCanvas: true }).setView([0, 0], 2);
    tileLayer.current = L.tileLayer(tiles.url, { attribution: tiles.attribution, maxZoom: 19 }).addTo(m);
    layer.current = L.layerGroup().addTo(m);
    map.current = m;
    return () => { m.remove(); fitted.current = 0; };
  }, []);
  useEffect(() => { tileLayer.current?.setOpacity(backdrop ? 1 : 0); }, [backdrop]);

  useEffect(() => {
    const g = layer.current, js = junctions.data;
    if (!g || !js || !roads.data) return;
    g.clearLayers();
    const at = (i: number): L.LatLngTuple => [js[i].lat, js[i].lng];
    if (fitted.current !== js.length) { map.current!.fitBounds(L.latLngBounds(js.map(j => [j.lat, j.lng]))); fitted.current = js.length; }
    const inTree = new Set(tree);
    const popup = (html: string) => L.popup().setContent(html);
    for (const r of roads.data) {
      if (!js[r.from] || !js[r.to]) continue;
      const color = r.closed ? '#e5383b' : ['#33506f', '#d99413', '#e2622b'][r.traffic];
      const line = L.polyline([at(r.from), at(r.to)], { color, weight: r.closed ? 4 : 3, dashArray: r.closed ? '6 7' : undefined, opacity: tree && !inTree.has(r.id) ? 0.25 : 0.9 }).addTo(g);
      line.bindPopup(popup(`<b>Road ${r.id}</b><br>${r.from} ${r.oneWay ? 'to' : 'and'} ${r.to} (${r.oneWay ? 'one-way' : 'two-way'})<br>${r.km.toFixed(2)} km, ${r.minutes.toFixed(1)} min<br>${r.closed ? 'Closed' : ['Light', 'Moderate', 'Heavy'][r.traffic] + ' traffic'}`));
      line.on('click', () => click.current.onRoad?.(r.id));
      if (inTree.has(r.id)) L.polyline([at(r.from), at(r.to)], { color: '#7b2cbf', weight: 5, interactive: false }).addTo(g);
      if (r.oneWay && js.length <= 1000) {            // arrow head pointing in the travel direction
        const a = js[r.from], b = js[r.to], k = Math.cos(a.lat * Math.PI / 180);
        const angle = Math.atan2((b.lng - a.lng) * k, b.lat - a.lat) * 180 / Math.PI;
        L.marker([a.lat + (b.lat - a.lat) * 0.65, a.lng + (b.lng - a.lng) * 0.65], { interactive: false,
          icon: L.divIcon({ className: 'arrow', html: `<i style="transform:rotate(${angle}deg)"></i>`, iconSize: [10, 10] }) }).addTo(g);
      }
    }
    if (path.length > 1) L.polyline(path.filter(i => js[i]).map(at), { color: '#0077b6', weight: 7, opacity: 0.85, interactive: false }).addTo(g);
    if (!path.length) for (const a of ambulances.data ?? []) if (a.incident >= 0 && !tree && !colors)
      L.polyline(a.route.path.filter(i => js[i]).map(at), { color: '#0a9396', weight: 5, opacity: 0.7, interactive: false }).addTo(g);
    for (const j of js) {
      const chosen = selected.indexOf(j.id);
      const fill = chosen === 0 ? '#0077b6' : chosen > 0 ? '#d00000' : colors?.get(j.id) ?? '#14263f';
      const dot = L.circleMarker(at(j.id), { radius: chosen >= 0 ? 8 : 5, color: '#fff', weight: 1.5, fillColor: fill, fillOpacity: 1 }).addTo(g);
      const linked = roads.data.filter(r => r.from === j.id || r.to === j.id);
      dot.bindPopup(popup(`<b>Junction ${j.id}</b><br>${linked.map(r => `Road ${r.id}: ${r.from}${r.oneWay ? ' → ' : ' ↔ '}${r.to}${r.closed ? ' (closed)' : ''}`).join('<br>')}`));
      dot.bindTooltip(String(j.id));
      dot.on('click', () => click.current.onJunction?.(j.id));
    }
    const pin = (i: number, cls: string, text: string, info: string, dx: number) => js[i] && L.marker(at(i), {
      icon: L.divIcon({ className: `pin ${cls}`, html: text, iconSize: [30, 20], iconAnchor: [dx, 22] }) }).bindPopup(popup(info)).addTo(g);
    for (const a of ambulances.data ?? []) pin(a.junction, a.available ? 'amb' : 'amb busy', `A${a.id}`, `<b>Ambulance ${a.id}</b><br>${a.status}<br>Junction ${a.junction}`, 32);
    for (const i of incidents.data ?? []) if (i.status !== 'Completed')
      pin(i.junction, `inc s${i.severity}`, `!${i.severity}`, `<b>Incident ${i.id}</b><br>Severity ${i.severity}, ${i.status}<br>Junction ${i.junction}`, -2);
  }, [junctions.data, roads.data, ambulances.data, incidents.data, path, tree, colors, selected]);

  return (
    <div>
      <State error={junctions.error || roads.error} loading={!junctions.data || !roads.data} />
      <div ref={box} className={tall ? 'map tall' : 'map'} />
      <div className="legend">
        <span><i style={{ background: '#33506f' }} />Road</span><span><i style={{ background: '#d99413' }} />Moderate</span>
        <span><i style={{ background: '#e2622b' }} />Heavy</span><span><i className="dash" />Closed</span><span>Arrow: one-way</span>
        <span>A: ambulance</span><span>!: incident</span>
        <label><input type="checkbox" checked={backdrop} onChange={e => setBackdrop(e.target.checked)} /> Street backdrop (the sample city is synthetic)</label>
      </div>
    </div>
  );
}
