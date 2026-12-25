import { createContext, useCallback, useContext, useEffect, useState } from 'react';
import { api } from '../services/api';

export interface AppActions {
  version: number;                                   // bumps after every change so all views reload
  refresh: () => void;
  notify: (message: string, failed?: boolean) => void;
  run: <T>(work: () => Promise<T>, done?: string | ((result: T) => string)) => Promise<T | undefined>;
}
export const AppContext = createContext<AppActions>(null!);
export const useApp = () => useContext(AppContext);

export function useData<T>(path: string, pollMs = 8000) {
  const { version } = useApp();
  const [data, setData] = useState<T>();
  const [error, setError] = useState('');
  const load = useCallback(() => {
    api<T>(path).then(d => { setData(d); setError(''); }).catch((e: Error) => setError(e.message));
  }, [path]);
  useEffect(() => {
    load();
    const timer = setInterval(load, pollMs);
    return () => clearInterval(timer);
  }, [load, version, pollMs]);
  return { data, error };
}
