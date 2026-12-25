import { ReactNode, useState } from 'react';

export function Panel({ title, actions, children }: { title?: string; actions?: ReactNode; children: ReactNode }) {
  return (
    <section className="panel">
      {(title || actions) && <header><h2>{title}</h2><div className="row">{actions}</div></header>}
      {children}
    </section>
  );
}
export function State({ error, loading }: { error: string; loading: boolean }) {
  if (error) return <p className="note bad" role="alert">{error}</p>;
  return loading ? <p className="note">Loading…</p> : null;
}
export const Sev = ({ n }: { n: number }) => <span className={`sev s${n}`}>{n}</span>;
export function Table({ head, rows, empty }: { head: string[]; rows: ReactNode[][]; empty: string }) {
  if (!rows.length) return <p className="note">{empty}</p>;
  return (
    <div className="scroll">
      <table>
        <thead><tr>{head.map((h, i) => <th key={i}>{h}</th>)}</tr></thead>
        <tbody>{rows.map((r, i) => <tr key={i}>{r.map((c, j) => <td key={j}>{c}</td>)}</tr>)}</tbody>
      </table>
    </div>
  );
}
export function Field({ label, children }: { label: string; children: ReactNode }) {
  return <label className="field"><span>{label}</span>{children}</label>;
}
// Numeric input held as text so an empty box stays empty (it is never silently turned into 0)
export function useNum(initial: string) {
  const [text, setText] = useState(initial);
  const value = text.trim() === '' ? null : Number(text);
  return { value, set: (v: number | string) => setText(String(v)), bind: { type: 'number', value: text, onChange: (e: { target: { value: string } }) => setText(e.target.value) } };
}
export const time = (s: number) => new Date(s * 1000).toLocaleString([], { month: 'short', day: 'numeric', hour: '2-digit', minute: '2-digit' });
