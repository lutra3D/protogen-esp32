export const wholeSource = { x: 0, y: 0, width: 1, height: 1 };
const clamp = (value, min, max) => Math.min(Math.max(value, min), max);

// Crop coordinates are fractions of the source. A ratio in this space
// accounts for the source dimensions, so a scaled preview cannot distort it.
export function cropFromDrag(anchor, point, ratio) {
  const left = point.x < anchor.x;
  const above = point.y < anchor.y;
  let width = Math.abs(point.x - anchor.x);
  let height = Math.abs(point.y - anchor.y);
  if (ratio) {
    const horizontalRoom = left ? anchor.x : 1 - anchor.x;
    const verticalRoom = above ? anchor.y : 1 - anchor.y;
    height = Math.min(Math.max(height, width / ratio), verticalRoom, horizontalRoom / ratio);
    width = height * ratio;
  }
  if (width < 0.001 || height < 0.001) return null;
  return { x: left ? anchor.x - width : anchor.x, y: above ? anchor.y - height : anchor.y, width, height };
}

export function fitCropRatio(crop, ratio) {
  const width = Math.min(crop.width, crop.height * ratio);
  const height = width / ratio;
  return {
    x: crop.x + (crop.width - width) / 2,
    y: crop.y + (crop.height - height) / 2,
    width,
    height
  };
}

export function updateCropField(crop, field, value, ratio) {
  const { x, y, width, height } = crop;
  if (field === "x") return { ...crop, x: clamp(value, 0, 1 - width) };
  if (field === "y") return { ...crop, y: clamp(value, 0, 1 - height) };
  if (ratio) {
    const maxWidth = Math.min(1 - x, (1 - y) * ratio);
    const minWidth = Math.min(maxWidth, Math.max(0.001, 0.001 * ratio));
    const nextWidth = clamp(field === "width" ? value : value * ratio, minWidth, maxWidth);
    return { x, y, width: nextWidth, height: nextWidth / ratio };
  }
  const room = field === "width" ? 1 - x : 1 - y;
  return { ...crop, [field]: clamp(value, Math.min(0.001, room), room) };
}

export function framePlacement(mode, sourceWidth, sourceHeight, displayWidth, displayHeight, crop) {
  const area = mode === "crop" ? crop : wholeSource;
  const source = {
    x: area.x * sourceWidth,
    y: area.y * sourceHeight,
    width: area.width * sourceWidth,
    height: area.height * sourceHeight
  };
  const widthScale = displayWidth / source.width;
  const heightScale = displayHeight / source.height;
  let scale = Math.min(widthScale, heightScale);
  if (mode === "width") scale = widthScale;
  if (mode === "height") scale = heightScale;
  const width = Math.max(1, Math.round(source.width * scale));
  const height = Math.max(1, Math.round(source.height * scale));
  return {
    source,
    target: { x: Math.floor((displayWidth - width) / 2), y: Math.floor((displayHeight - height) / 2), width, height }
  };
}
