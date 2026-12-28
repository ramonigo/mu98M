const test = require('node:test');
const assert = require('node:assert/strict');
const {
  buildItemCatalog,
  buildPixPayload,
  decodeItem,
  encodeItem,
  findWarehouseSlot,
  normalizeBundle,
  parseProductImage,
  productItems,
  warehouseOccupancy
} = require('../lib/shop');

test('loja: inclui somente as variantes reais do Fenrir customizado', () => {
  const catalog = buildItemCatalog(() => ({ defs: [] }));
  assert.deepEqual(catalog.defs.map((item) => [item.section, item.index, item.name]), [
    [13, 37, 'Fenrir Vermelho'],
    [13, 38, 'Fenrir Azul'],
    [13, 39, 'Fenrir Preto']
  ]);
});

test('loja: codifica e decodifica item comum e Fenrir estendido', () => {
  for (const item of [
    { section: 0, item_index: 16 },
    { section: 13, item_index: 37 },
    { section: 13, item_index: 39 }
  ]) {
    const bytes = encodeItem({ ...item, item_level: 9, has_skill: 1, has_luck: 1, option_add: 4, excellent: 0, durability: 255 }, 123456);
    assert.equal(bytes.length, 10);
    assert.deepEqual(decodeItem(bytes), { section: item.section, index: item.item_index });
  }
});

test('loja: encontra espaço sem sobrepor item 2x2 no baú', () => {
  const warehouse = Buffer.alloc(1200, 0xff);
  const first = encodeItem({ section: 13, item_index: 37, item_level: 0, durability: 255 }, 123);
  first.copy(warehouse, 0);
  const catalog = buildItemCatalog(() => ({ defs: [] }));
  const occupied = warehouseOccupancy(warehouse, catalog.map);
  assert.deepEqual(occupied.slice(0, 10), [true, true, false, false, false, false, false, false, true, true]);
  assert.deepEqual(findWarehouseSlot(occupied, 2, 2), { slot: 2, x: 2, y: 0, width: 2, height: 2 });
});

test('PIX: cria payload oficial com valor, identificador e CRC', () => {
  const payload = buildPixPayload({ key: 'pix@example.com', name: 'MU98M', city: 'Sao Paulo', amount: 12.34, txid: 'MZ42' });
  assert.match(payload, /^00020126/);
  assert.match(payload, /pix@example\.com/);
  assert.match(payload, /540512\.34/);
  assert.match(payload, /MZ42/);
  assert.match(payload, /6304[0-9A-F]{4}$/);
});

test('loja: produto de set expande todas as peças do pacote', () => {
  const bundle = [{ section: 7, index: 16 }, { section: 8, index: 16 }, { section: 9, index: 16 }, { section: 10, index: 16 }, { section: 11, index: 16 }];
  assert.deepEqual(normalizeBundle(JSON.stringify(bundle)), bundle);
  assert.deepEqual(productItems({ section: 8, item_index: 16, bundle_items: JSON.stringify(bundle) }), bundle);
  assert.deepEqual(productItems({ section: 0, item_index: 17, bundle_items: null }), [{ section: 0, index: 17 }]);
});

test('loja: aceita foto personalizada segura para o produto', () => {
  const image = parseProductImage(`data:image/png;base64,${Buffer.from('imagem').toString('base64')}`);
  assert.equal(image.ok, true);
  assert.equal(image.mime, 'image/png');
  assert.equal(image.data.toString(), 'imagem');
  assert.equal(parseProductImage('data:image/svg+xml;base64,PHN2Zz4=').ok, false);
});
