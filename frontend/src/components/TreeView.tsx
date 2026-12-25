import { ReactNode } from 'react';
export interface TreeNode { key: string; label: ReactNode; children: TreeNode[] }

// Top-down SVG drawing of a binary tree (AVL tree and heap)
export function BinaryTree({ root }: { root: BNode | null }) {
  if (!root) return <p className="note">The tree is empty.</p>;
  const nodes: { x: number; y: number; n: BNode }[] = [], links: [number, number, number, number][] = [];
  let column = 0;
  const place = (n: BNode, depth: number): number => {      // in-order gives each node its own column
    const left = n.left ? place(n.left, depth + 1) : null;
    const x = column++ * 46 + 24, y = depth * 58 + 24;
    nodes.push({ x, y, n });
    if (left !== null) links.push([x, y, left, y + 58]);
    if (n.right) links.push([x, y, place(n.right, depth + 1), y + 58]);
    return x;
  };
  place(root, 0);
  const w = column * 46 + 4, h = Math.max(...nodes.map(p => p.y)) + 34;
  return (
    <div className="scroll">
      <svg width={w} height={h} role="img" aria-label="Binary tree diagram">
        {links.map((l, i) => <line key={i} x1={l[0]} y1={l[1]} x2={l[2]} y2={l[3]} className="link" />)}
        {nodes.map(({ x, y, n }) => (
          <g key={n.id} transform={`translate(${x},${y})`}>
            <circle r="18" className={n.tone ?? 'node'} /><text textAnchor="middle" dy="4">{n.id}</text>
            <title>{n.title}</title>
          </g>
        ))}
      </svg>
    </div>
  );
}
export interface BNode { id: number; title: string; tone?: string; left: BNode | null; right: BNode | null }
