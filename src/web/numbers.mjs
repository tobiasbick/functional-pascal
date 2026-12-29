// [Documentation](../../docs/pascal/program-structure/compiler/web.md)

// Convert a nonnegative binary64 value to an exact sequence of decimal digits.
// The exponent gives the position of the first digit relative to the point.
function decimal(value) {
  if (Number.isInteger(value)) {
    const digits = BigInt(value).toString();
    return [digits,digits.length-1];
  }
  const bits = new DataView(new ArrayBuffer(8));
  bits.setFloat64(0,value);
  const field = bits.getUint32(0) >>> 20;
  const fraction = bits.getBigUint64(0) & ((1n << 52n)-1n);
  const significand = field ? fraction + (1n << 52n) : fraction;
  const places = 1075 - Math.max(field,1);
  const digits = (significand * 5n ** BigInt(places)).toString();
  return [digits,digits.length-places-1];
}

// Keep count digits. Round once, with ties going to the even neighbor.
function round(digits,count) {
  if (count < 0) return '0';
  if (count >= digits.length) return digits.padEnd(count,'0');
  const head = digits.slice(0,count) || '0';
  const rest = digits.slice(count);
  const up = rest[0] > '5' || (rest[0] === '5' &&
    (/[1-9]/.test(rest.slice(1)) || Number(head.at(-1))%2));
  return up ? String(BigInt(head)+1n) : head;
}

function fixed(digits,places,alternate) {
  if (!places) return digits+(alternate ? '.' : '');
  digits = digits.padStart(places+1,'0');
  return digits.slice(0,-places)+'.'+digits.slice(-places);
}

// Format the unsigned magnitude for the CUI shim. Conversion is the printf
// letter, precision counts places or significant digits, and alternate keeps
// the point and trailing zeros. The shim supplies the sign, width and padding.
export function magnitude(value,conversion,precision,alternate) {
  const format = conversion.toLowerCase();
  const n = Math.min(300,precision < 0 ? 6 : precision);
  let result;
  if (!Number.isFinite(value)) result = Number.isNaN(value) ? 'nan' : 'inf';
  else {
    let [digits,exponent] = decimal(value);
    if (format === 'f') return fixed(round(digits,exponent+1+n),n,alternate);
    const count = format === 'e' ? n+1 : n || 1;
    digits = round(digits,count);
    if (digits.length > count) {
      exponent++;
      digits = digits.slice(0,count);
    }
    const scientific = format === 'e' || exponent < -4 || exponent >= count;
    result = fixed(digits,scientific ? count-1 : count-1-exponent,alternate);
    if (format === 'g' && !alternate && result.includes('.'))
      result = result.replace(/0+$/,'').replace(/\.$/,'');
    if (scientific) result += 'e'+(exponent < 0 ? '-' : '+')+String(Math.abs(exponent)).padStart(2,'0');
  }
  return format === conversion ? result : result.toUpperCase();
}
