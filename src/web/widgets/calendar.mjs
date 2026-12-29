// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

export const day = 86400000;
export const date = n => new Date(n*day).toISOString().slice(0,10);

// Use UTC arithmetic for civil dates. Date.UTC would add 1900 to years below 100.
export function ordinal(w,p,first=false) {
  const d = new Date(0);
  d.setUTCFullYear(w.read(p),w.read(p+4)-1,first ? 1 : w.read(p+8));
  return d.getTime()/day;
}
