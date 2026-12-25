import { CityMap } from '../maps/CityMap';
import { Panel } from '../components/ui';
export default function MapPage() {
  return <Panel title="Live city"><p className="note">Click any road or junction for details. Teal lines are ambulances responding now.</p><CityMap tall /></Panel>;
}
