import { StrictMode, useCallback, useEffect, useMemo, useState } from 'react';
import { createRoot } from 'react-dom/client';
import '@fontsource/ibm-plex-sans/latin-400.css';
import '@fontsource/ibm-plex-sans/latin-600.css';
import './styles/app.css';
import { AppContext, AppActions } from './hooks';
import { pages, Shell } from './layouts/Shell';
import Overview from './pages/Overview';
import MapPage from './pages/MapPage';
import Incidents from './pages/Incidents';
import PriorityQueue from './pages/PriorityQueue';
import Ambulances from './pages/Ambulances';
import Hierarchy from './pages/Hierarchy';
import RoutePlanner from './pages/RoutePlanner';
import Algorithms from './pages/Algorithms';
import Roads from './pages/Roads';
import Radio from './pages/Radio';
import Performance from './pages/Performance';
import Settings from './pages/Settings';

const views = { overview: Overview, map: MapPage, incidents: Incidents, queue: PriorityQueue, ambulances: Ambulances, hierarchy: Hierarchy,
  routes: RoutePlanner, algorithms: Algorithms, roads: Roads, radio: Radio, performance: Performance, settings: Settings };
const current = () => (pages.find(p => p[0] === location.hash.slice(1))?.[0] ?? 'overview');

function App() {
  const [page, setPage] = useState(current);
  const [version, setVersion] = useState(0);
  const [toast, setToast] = useState<{ text: string; failed: boolean }>();
  useEffect(() => { const f = () => setPage(current()); addEventListener('hashchange', f); return () => removeEventListener('hashchange', f); }, []);
  useEffect(() => { if (!toast) return; const t = setTimeout(() => setToast(undefined), 6000); return () => clearTimeout(t); }, [toast]);
  const refresh = useCallback(() => setVersion(v => v + 1), []);
  const notify = useCallback((text: string, failed = false) => setToast({ text, failed }), []);
  const actions = useMemo<AppActions>(() => ({
    version, refresh, notify,
    run: async (work, done) => {
      try {
        const result = await work();
        if (done) { notify(typeof done === 'function' ? done(result) : done); refresh(); }
        return result;
      } catch (e) { notify((e as Error).message, true); refresh(); return undefined; }
    },
  }), [version, refresh, notify]);
  const View = views[page];
  return (
    <AppContext.Provider value={actions}>
      <Shell page={page}><View /></Shell>
      {toast && <div className={toast.failed ? 'toast bad' : 'toast'} role="status" onClick={() => setToast(undefined)}>{toast.text}</div>}
    </AppContext.Provider>
  );
}
createRoot(document.getElementById('root')!).render(<StrictMode><App /></StrictMode>);
