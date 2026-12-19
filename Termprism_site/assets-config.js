/* URL base onde os arquivos estáticos de mídia (GIFs e imagens) estão hospedados. */
export const ASSETS_BASE_URL = 'https://termprism-assets.web.app';

export function assetUrl(path) {
  const clean = String(path || '').replace(/^\/+/, '');
  return `${ASSETS_BASE_URL.replace(/\/+$/, '')}/${clean}`;
}
