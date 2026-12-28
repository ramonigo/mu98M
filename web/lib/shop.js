const crypto = require('crypto');
const QRCode = require('qrcode');

const CUSTOM_ITEMS = Object.freeze([
  { section: 13, index: 37, name: 'Fenrir Vermelho', width: 2, height: 2, haveSerial: 1 },
  { section: 13, index: 38, name: 'Fenrir Azul', width: 2, height: 2, haveSerial: 1 },
  { section: 13, index: 39, name: 'Fenrir Preto', width: 2, height: 2, haveSerial: 1 }
]);

const SEED_PRODUCTS = Object.freeze([
  { name: 'Sword of Destruction', category: 'Armas', section: 0, index: 16, price: 350 },
  { name: 'Dark Breaker', category: 'Armas', section: 0, index: 17, price: 500 },
  { name: 'Thunder Blade', category: 'Armas', section: 0, index: 18, price: 520 },
  { name: 'Chaos Dragon Axe', category: 'Armas', section: 2, index: 6, price: 420 },
  { name: 'Dragon Spear', category: 'Armas', section: 3, index: 10, price: 480 },
  { name: 'Saint Crossbow', category: 'Armas', section: 4, index: 16, price: 350 },
  { name: 'Celestial Bow', category: 'Armas', section: 4, index: 17, price: 500 },
  { name: 'Staff of Destruction', category: 'Armas', section: 5, index: 8, price: 350 },
  { name: 'Dragon Soul Staff', category: 'Armas', section: 5, index: 9, price: 500 },
  { name: 'Dragon Set Completo', category: 'Sets completos', setIndex: 1, price: 650 },
  { name: 'Legendary Set Completo', category: 'Sets completos', setIndex: 3, price: 650 },
  { name: 'Guardian Set Completo', category: 'Sets completos', setIndex: 14, price: 700 },
  { name: 'Black Dragon Set Completo', category: 'Sets completos', setIndex: 16, price: 900 },
  { name: 'Dark Phoenix Set Completo', category: 'Sets completos', setIndex: 17, price: 1100 },
  { name: 'Grand Soul Set Completo', category: 'Sets completos', setIndex: 18, price: 1000 },
  { name: 'Divine Set Completo', category: 'Sets completos', setIndex: 19, price: 1000 },
  { name: 'Storm Crow Set Completo', category: 'Sets completos', setIndex: 15, price: 850 },
  { name: 'Thunder Hawk Set Completo', category: 'Sets completos', setIndex: 20, price: 1050 },
  { name: 'Great Dragon Set Completo', category: 'Sets completos', setIndex: 21, price: 1300 },
  { name: 'Wings of Spirits', category: 'Asas', section: 12, index: 3, price: 550 },
  { name: 'Wings of Soul', category: 'Asas', section: 12, index: 4, price: 550 },
  { name: 'Wings of Dragon', category: 'Asas', section: 12, index: 5, price: 600 },
  { name: 'Wings of Darkness', category: 'Asas', section: 12, index: 6, price: 600 },
  { name: 'Guardian Angel', category: 'Pets', section: 13, index: 0, price: 100, level: 0, skill: 0, luck: 0, add: 0 },
  { name: 'Imp', category: 'Pets', section: 13, index: 1, price: 120, level: 0, skill: 0, luck: 0, add: 0 },
  { name: 'Ring of Ice', category: 'Anéis e pingentes', section: 13, index: 8, price: 90, level: 0, skill: 0, luck: 0, add: 0 },
  { name: 'Ring of Poison', category: 'Anéis e pingentes', section: 13, index: 9, price: 90, level: 0, skill: 0, luck: 0, add: 0 },
  { name: 'Pendant of Lightning', category: 'Anéis e pingentes', section: 13, index: 12, price: 110, level: 0, skill: 0, luck: 0, add: 0 },
  { name: 'Pendant of Fire', category: 'Anéis e pingentes', section: 13, index: 13, price: 110, level: 0, skill: 0, luck: 0, add: 0 },
  { name: 'Fenrir Vermelho', category: 'Pets', section: 13, index: 37, price: 800, level: 0, skill: 0, luck: 0, add: 0 },
  { name: 'Fenrir Azul', category: 'Pets', section: 13, index: 38, price: 1000, level: 0, skill: 0, luck: 0, add: 0 },
  { name: 'Fenrir Preto', category: 'Pets', section: 13, index: 39, price: 1200, level: 0, skill: 0, luck: 0, add: 0 }
]);

function itemKey(section, index) {
  return `${Number(section)}:${Number(index)}`;
}

function buildItemCatalog(getItemDefs) {
  const result = getItemDefs();
  if (result && typeof result.then === 'function') {
    return result.then((resolved) => buildItemCatalog(() => resolved));
  }
  const base = result.defs.map((item) => ({ ...item }));
  const map = new Map(base.map((item) => [itemKey(item.section, item.index), item]));
  for (const item of CUSTOM_ITEMS) {
    if (!map.has(itemKey(item.section, item.index))) {
      base.push({ ...item, slot: 8 });
      map.set(itemKey(item.section, item.index), { ...item, slot: 8 });
    }
  }
  return { defs: base, map };
}

function imageFor(section, index) {
  const ext = Number(section) === 13 && [37, 38, 39].includes(Number(index)) ? 'png' : 'jpg';
  return `/assets/items/${Number(section)}/${Number(index)}.${ext}`;
}

function normalizeBundle(value) {
  if (!value) return [];
  let parsed = value;
  if (Buffer.isBuffer(parsed)) parsed = parsed.toString('utf8');
  if (typeof parsed === 'string') {
    try { parsed = JSON.parse(parsed); } catch { return []; }
  }
  if (!Array.isArray(parsed)) return [];
  return parsed.map((item) => ({ section: Number(item.section), index: Number(item.index) }))
    .filter((item) => Number.isInteger(item.section) && Number.isInteger(item.index) && item.section >= 0 && item.index >= 0);
}

function productItems(product) {
  const bundle = normalizeBundle(product.bundle_items);
  return bundle.length ? bundle : [{ section: Number(product.section), index: Number(product.item_index) }];
}

function completeSetItems(catalogMap, index) {
  return [7, 8, 9, 10, 11].filter((section) => catalogMap.has(itemKey(section, index)))
    .map((section) => ({ section, index: Number(index) }));
}

function enrichProduct(product) {
  const items = productItems(product);
  const hasCustomImage = Boolean(Number(product.has_custom_image));
  return {
    ...product,
    image_url: hasCustomImage ? `/shop/product-images/${Number(product.id)}` : (product.image_url || imageFor(product.section, product.item_index)),
    bundle_count: items.length,
    is_bundle: items.length > 1,
    image_kind: hasCustomImage ? 'custom' : ([37, 38, 39].includes(Number(product.item_index)) && Number(product.section) === 13
      ? 'fenrir' : (items.length > 1 ? 'set' : 'item')
    )
  };
}

function getItemCode(section, index) {
  const maxItemType = 32;
  const maxItemVanilla = 16 * maxItemType;
  const maxItemExPerSection = 512 - maxItemType;
  if (index < maxItemType) return section * maxItemType + index;
  return maxItemVanilla + section * maxItemExPerSection + (index - maxItemType);
}

function splitItemCode(itemCode) {
  if (itemCode < 512) return { section: Math.floor(itemCode / 32), index: itemCode % 32 };
  return {
    section: Math.floor((itemCode - 512) / 480),
    index: ((itemCode - 512) % 480) + 32
  };
}

function isEmptyItem(bytes) {
  return bytes[0] === 0xff && (bytes[7] & 0x80) === 0x80 && (bytes[9] & 0xf0) === 0xf0;
}

function decodeItem(bytes) {
  if (!bytes || bytes.length < 10 || isEmptyItem(bytes)) return null;
  const code = bytes[0] | ((bytes[9] & 0xf0) * 32) | ((bytes[7] & 0x80) * 2);
  return splitItemCode(code);
}

function encodeItem(product, serial) {
  const code = getItemCode(Number(product.section), Number(product.item_index));
  const bytes = Buffer.alloc(10, 0xff);
  bytes[0] = code & 0xff;
  bytes[1] = (Number(product.item_level) & 0x0f) * 8;
  if (Number(product.has_skill)) bytes[1] |= 0x80;
  if (Number(product.has_luck)) bytes[1] |= 0x04;
  bytes[1] |= Number(product.option_add) & 3;
  bytes[2] = Math.max(1, Math.min(255, Number(product.durability) || 255));
  const safeSerial = Number(serial) >>> 0;
  bytes[3] = (safeSerial >>> 24) & 0xff;
  bytes[4] = (safeSerial >>> 16) & 0xff;
  bytes[5] = (safeSerial >>> 8) & 0xff;
  bytes[6] = safeSerial & 0xff;
  bytes[7] = Number(product.excellent) & 0x3f;
  if (code & 0x100) bytes[7] |= 0x80;
  if (Number(product.option_add) > 3) bytes[7] |= 0x40;
  bytes[8] = 0;
  bytes[9] = (((code >> 9) & 0x0f) << 4) | (Number(product.section) & 0x0f);
  return bytes;
}

function normalizeWarehouse(value) {
  const output = Buffer.alloc(1200, 0xff);
  if (value) Buffer.from(value).copy(output, 0, 0, Math.min(1200, value.length));
  return output;
}

function warehouseOccupancy(buffer, defs) {
  const occupied = Array(120).fill(false);
  for (let slot = 0; slot < 120; slot += 1) {
    const item = decodeItem(buffer.subarray(slot * 10, slot * 10 + 10));
    if (!item) continue;
    const def = defs.get(itemKey(item.section, item.index)) || { width: 1, height: 1 };
    const x = slot % 8;
    const y = Math.floor(slot / 8);
    for (let dy = 0; dy < Math.max(1, Number(def.height)); dy += 1) {
      for (let dx = 0; dx < Math.max(1, Number(def.width)); dx += 1) {
        if (x + dx < 8 && y + dy < 15) occupied[(y + dy) * 8 + x + dx] = true;
      }
    }
  }
  return occupied;
}

function findWarehouseSlot(occupied, width, height) {
  const w = Math.max(1, Number(width));
  const h = Math.max(1, Number(height));
  for (let y = 0; y <= 15 - h; y += 1) {
    for (let x = 0; x <= 8 - w; x += 1) {
      let free = true;
      for (let dy = 0; dy < h && free; dy += 1) {
        for (let dx = 0; dx < w; dx += 1) {
          if (occupied[(y + dy) * 8 + x + dx]) { free = false; break; }
        }
      }
      if (free) return { slot: y * 8 + x, x, y, width: w, height: h };
    }
  }
  return null;
}

function occupy(occupied, place) {
  for (let dy = 0; dy < place.height; dy += 1) {
    for (let dx = 0; dx < place.width; dx += 1) {
      occupied[(place.y + dy) * 8 + place.x + dx] = true;
    }
  }
}

function tlv(id, value) {
  const text = String(value || '');
  return `${id}${String(Buffer.byteLength(text, 'utf8')).padStart(2, '0')}${text}`;
}

function crc16(value) {
  let crc = 0xffff;
  for (const byte of Buffer.from(value, 'utf8')) {
    crc ^= byte << 8;
    for (let bit = 0; bit < 8; bit += 1) crc = (crc & 0x8000) ? ((crc << 1) ^ 0x1021) & 0xffff : (crc << 1) & 0xffff;
  }
  return crc.toString(16).toUpperCase().padStart(4, '0');
}

function pixText(value, max) {
  return String(value || '').normalize('NFD').replace(/[\u0300-\u036f]/g, '').replace(/[^A-Za-z0-9 .-]/g, '').trim().toUpperCase().slice(0, max);
}

function buildPixPayload({ key, name, city, amount, txid }) {
  const merchant = tlv('00', 'BR.GOV.BCB.PIX') + tlv('01', String(key || '').trim());
  const additional = tlv('05', pixText(txid || '***', 25) || '***');
  const base = tlv('00', '01') + tlv('26', merchant) + tlv('52', '0000') + tlv('53', '986') +
    tlv('54', Number(amount).toFixed(2)) + tlv('58', 'BR') + tlv('59', pixText(name, 25) || 'MUZEUS') +
    tlv('60', pixText(city, 15) || 'SAO PAULO') + tlv('62', additional) + '6304';
  return base + crc16(base);
}

function csrf(req) {
  if (!req.session.shopCsrf) req.session.shopCsrf = crypto.randomBytes(32).toString('hex');
  return req.session.shopCsrf;
}

function validCsrf(req) {
  const expected = String(req.session.shopCsrf || '');
  const received = String(req.body.csrf || '');
  if (!expected || expected.length !== received.length) return false;
  return crypto.timingSafeEqual(Buffer.from(expected), Buffer.from(received));
}

function parseProof(dataUrl) {
  const match = String(dataUrl || '').match(/^data:(image\/(?:png|jpeg|webp)|application\/pdf);base64,([A-Za-z0-9+/=]+)$/);
  if (!match) return { ok: false, error: 'Envie uma imagem PNG, JPG, WEBP ou um PDF.' };
  const data = Buffer.from(match[2], 'base64');
  if (!data.length || data.length > 5 * 1024 * 1024) return { ok: false, error: 'O comprovante deve ter no máximo 5 MB.' };
  return { ok: true, mime: match[1], data };
}

function parseProductImage(dataUrl) {
  const match = String(dataUrl || '').match(/^data:(image\/(?:png|jpeg|webp));base64,([A-Za-z0-9+/=]+)$/);
  if (!match) return { ok: false, error: 'Envie uma imagem PNG, JPG ou WEBP.' };
  const data = Buffer.from(match[2], 'base64');
  if (!data.length || data.length > 4 * 1024 * 1024) return { ok: false, error: 'A imagem do produto deve ter no máximo 4 MB.' };
  return { ok: true, mime: match[1], data };
}

async function ensureShopSchema(pool, getItemDefs) {
  await pool.query(`CREATE TABLE IF NOT EXISTS web_shop_settings (
    id TINYINT UNSIGNED NOT NULL PRIMARY KEY,
    pix_key VARCHAR(160) NOT NULL DEFAULT '',
    pix_name VARCHAR(80) NOT NULL DEFAULT '',
    pix_city VARCHAR(40) NOT NULL DEFAULT 'SAO PAULO',
    coin_price DECIMAL(10,4) NOT NULL DEFAULT 0.1000,
    sales_enabled TINYINT(1) NOT NULL DEFAULT 0,
    updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
  )`);
  await pool.query('INSERT IGNORE INTO web_shop_settings (id) VALUES (1)');
  await pool.query(`CREATE TABLE IF NOT EXISTS web_coin_wallet (
    account_id VARCHAR(10) NOT NULL PRIMARY KEY,
    balance BIGINT UNSIGNED NOT NULL DEFAULT 0,
    updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
  )`);
  await pool.query(`CREATE TABLE IF NOT EXISTS web_coin_orders (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
    account_id VARCHAR(10) NOT NULL,
    coins INT UNSIGNED NOT NULL,
    amount_brl DECIMAL(12,2) NOT NULL,
    pix_key VARCHAR(160) NOT NULL,
    pix_name VARCHAR(80) NOT NULL,
    pix_city VARCHAR(40) NOT NULL,
    status VARCHAR(24) NOT NULL DEFAULT 'awaiting_proof',
    proof_mime VARCHAR(40) NULL,
    proof_data MEDIUMBLOB NULL,
    reviewed_by VARCHAR(32) NULL,
    reviewed_at DATETIME NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    KEY idx_coin_orders_status (status, created_at),
    KEY idx_coin_orders_account (account_id, created_at)
  )`);
  await pool.query(`CREATE TABLE IF NOT EXISTS web_coin_ledger (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
    account_id VARCHAR(10) NOT NULL,
    delta BIGINT NOT NULL,
    balance_after BIGINT UNSIGNED NOT NULL,
    reason VARCHAR(80) NOT NULL,
    reference_type VARCHAR(24) NOT NULL,
    reference_id BIGINT UNSIGNED NOT NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    UNIQUE KEY uq_coin_reference (reference_type, reference_id),
    KEY idx_coin_ledger_account (account_id, created_at)
  )`);
  await pool.query(`CREATE TABLE IF NOT EXISTS web_shop_products (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
    name VARCHAR(100) NOT NULL,
    category VARCHAR(50) NOT NULL,
    section SMALLINT UNSIGNED NOT NULL,
    item_index SMALLINT UNSIGNED NOT NULL,
    bundle_items JSON NULL,
    item_level TINYINT UNSIGNED NOT NULL DEFAULT 0,
    has_skill TINYINT(1) NOT NULL DEFAULT 0,
    has_luck TINYINT(1) NOT NULL DEFAULT 0,
    option_add TINYINT UNSIGNED NOT NULL DEFAULT 0,
    excellent TINYINT UNSIGNED NOT NULL DEFAULT 0,
    durability TINYINT UNSIGNED NOT NULL DEFAULT 255,
    price_coins INT UNSIGNED NOT NULL,
    image_url VARCHAR(255) NOT NULL DEFAULT '',
    active TINYINT(1) NOT NULL DEFAULT 1,
    sort_order INT NOT NULL DEFAULT 0,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    KEY idx_shop_products_active (active, category, sort_order)
  )`);
  const [bundleColumns] = await pool.query(
    `SELECT 1 FROM INFORMATION_SCHEMA.COLUMNS
     WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'web_shop_products' AND COLUMN_NAME = 'bundle_items'
     LIMIT 1`
  );
  if (!bundleColumns.length) await pool.query('ALTER TABLE web_shop_products ADD COLUMN bundle_items JSON NULL AFTER item_index');
  await pool.query(`CREATE TABLE IF NOT EXISTS web_shop_product_images (
    product_id INT UNSIGNED NOT NULL PRIMARY KEY,
    image_mime VARCHAR(40) NOT NULL,
    image_data MEDIUMBLOB NOT NULL,
    updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
  )`);
  await pool.query(`CREATE TABLE IF NOT EXISTS web_shop_orders (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
    account_id VARCHAR(10) NOT NULL,
    total_coins INT UNSIGNED NOT NULL,
    status VARCHAR(24) NOT NULL DEFAULT 'delivered',
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    KEY idx_shop_orders_account (account_id, created_at)
  )`);
  await pool.query(`CREATE TABLE IF NOT EXISTS web_shop_order_items (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
    order_id BIGINT UNSIGNED NOT NULL,
    product_id INT UNSIGNED NOT NULL,
    name VARCHAR(100) NOT NULL,
    quantity SMALLINT UNSIGNED NOT NULL,
    unit_price INT UNSIGNED NOT NULL,
    item_snapshot JSON NOT NULL,
    KEY idx_shop_order_items_order (order_id)
  )`);

  const { map } = await buildItemCatalog(getItemDefs);
  let sort = 10;
  for (const seed of SEED_PRODUCTS) {
    const bundle = seed.setIndex === undefined ? [] : completeSetItems(map, seed.setIndex);
    if (seed.setIndex !== undefined && bundle.length < 4) continue;
    const section = bundle.length ? 8 : seed.section;
    const index = bundle.length ? seed.setIndex : seed.index;
    if (!map.has(itemKey(section, index))) continue;
    const level = seed.level ?? 9; const skill = seed.skill ?? (bundle.length ? 0 : 1); const luck = seed.luck ?? 1;
    const add = seed.add ?? 4; const excellent = seed.excellent ?? 0;
    await pool.query(
      `INSERT INTO web_shop_products
       (name, category, section, item_index, bundle_items, item_level, has_skill, has_luck, option_add, excellent, durability, price_coins, image_url, sort_order)
       SELECT ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, 255, ?, ?, ?
       WHERE NOT EXISTS (SELECT 1 FROM web_shop_products WHERE name = ?)`,
      [seed.name, seed.category, section, index, bundle.length ? JSON.stringify(bundle) : null, level, skill, luck, add, excellent, seed.price, imageFor(section, index), sort, seed.name]
    );
    sort += 10;
  }
  await pool.query("UPDATE web_shop_products SET active = 0 WHERE bundle_items IS NULL AND category = 'Sets' AND name REGEXP ' (Helm|Armor|Pants|Gloves|Boots)$'");
}

function noticeFromQuery(req) {
  return {
    notice: req.query.ok ? { type: 'success', text: String(req.query.ok) } : null,
    error: req.query.err ? { type: 'danger', text: String(req.query.err) } : null
  };
}

async function serialFrom(conn) {
  const [rows] = await conn.query('CALL WZ_GetItemSerial()');
  if (Array.isArray(rows?.[0])) return Number(rows[0][0]?.Result || 0);
  return Number(rows?.[0]?.Result || 0);
}

function registerShop(app, deps) {
  const { pool, requireUser, requireAdmin, requireAdminPasswordChange, ensureAccountOffline, getItemDefs } = deps;

  app.get('/shop', async (req, res) => {
    const [products] = await pool.query(`SELECT p.*, i.product_id IS NOT NULL AS has_custom_image
      FROM web_shop_products p LEFT JOIN web_shop_product_images i ON i.product_id = p.id
      WHERE p.active = 1 ORDER BY p.category, p.sort_order, p.id`);
    const loggedIn = Boolean(req.session?.user?.id);
    const [walletRows] = loggedIn
      ? await pool.query('SELECT balance FROM web_coin_wallet WHERE account_id = ? LIMIT 1', [req.session.user.id])
      : [[]];
    res.render('shop', {
      products: products.map(enrichProduct),
      loggedIn, balance: Number(walletRows[0]?.balance || 0), csrf: loggedIn ? csrf(req) : '', ...noticeFromQuery(req),
      page: 'shop', pageTitle: 'MuZeus - Loja'
    });
  });

  app.get('/shop/product-images/:id', async (req, res) => {
    const id = Number(req.params.id);
    if (!Number.isInteger(id) || id < 1) return res.sendStatus(404);
    const [rows] = await pool.query('SELECT image_mime, image_data FROM web_shop_product_images WHERE product_id = ? LIMIT 1', [id]);
    if (!rows[0]?.image_data) return res.sendStatus(404);
    res.set('Cache-Control', 'public, max-age=3600');
    res.type(rows[0].image_mime);
    return res.send(rows[0].image_data);
  });

  app.post('/shop/checkout', requireUser, async (req, res) => {
    if (!validCsrf(req)) return res.sendStatus(403);
    const fail = (message) => res.redirect(`/shop?err=${encodeURIComponent(message)}`);
    let cart;
    try { cart = JSON.parse(String(req.body.cart_json || '[]')); } catch { return fail('Carrinho inválido.'); }
    if (!Array.isArray(cart) || cart.length === 0 || cart.length > 30) return fail('Seu carrinho está vazio ou é muito grande.');
    const quantities = new Map();
    for (const row of cart) {
      const id = Number(row.id);
      const qty = Number(row.qty);
      if (!Number.isInteger(id) || !Number.isInteger(qty) || qty < 1 || qty > 10) return fail('Quantidade inválida no carrinho.');
      quantities.set(id, Math.min(10, (quantities.get(id) || 0) + qty));
    }
    if (!(await ensureAccountOffline(req.session.user.id))) return fail('Desconecte sua conta do jogo para receber os itens no baú.');
    const conn = await pool.getConnection();
    try {
      await conn.beginTransaction();
      const ids = [...quantities.keys()];
      const [products] = await conn.query(`SELECT * FROM web_shop_products WHERE active = 1 AND id IN (${ids.map(() => '?').join(',')}) FOR UPDATE`, ids);
      if (products.length !== ids.length) throw new Error('Um dos produtos não está mais disponível.');
      const total = products.reduce((sum, p) => sum + Number(p.price_coins) * quantities.get(Number(p.id)), 0);
      await conn.query('INSERT IGNORE INTO web_coin_wallet (account_id) VALUES (?)', [req.session.user.id]);
      const [walletRows] = await conn.query('SELECT balance FROM web_coin_wallet WHERE account_id = ? FOR UPDATE', [req.session.user.id]);
      const balance = Number(walletRows[0]?.balance || 0);
      if (balance < total) throw new Error('Saldo de coins insuficiente.');
      const [warehouseRows] = await conn.query('SELECT Items, Money, pw FROM warehouse WHERE AccountID = ? FOR UPDATE', [req.session.user.id]);
      const warehouse = normalizeWarehouse(warehouseRows[0]?.Items);
      const { map } = await buildItemCatalog(getItemDefs);
      const occupied = warehouseOccupancy(warehouse, map);
      const placements = [];
      for (const product of products) {
        const productBundle = productItems(product);
        for (let qty = 0; qty < quantities.get(Number(product.id)); qty += 1) {
          for (const bundleItem of productBundle) {
            const def = map.get(itemKey(bundleItem.section, bundleItem.index));
            if (!def) throw new Error(`Uma peça de ${product.name} não existe na configuração atual do jogo.`);
            const place = findWarehouseSlot(occupied, def.width, def.height);
            if (!place) throw new Error('Não há espaço suficiente no baú para todos os itens.');
            occupy(occupied, place);
            placements.push({ product: { ...product, section: bundleItem.section, item_index: bundleItem.index }, place });
          }
        }
      }
      for (const entry of placements) {
        const serial = await serialFrom(conn);
        if (serial <= 0) throw new Error('Não foi possível gerar o serial de um item.');
        encodeItem(entry.product, serial).copy(warehouse, entry.place.slot * 10);
      }
      if (warehouseRows.length) {
        await conn.query('UPDATE warehouse SET Items = ? WHERE AccountID = ?', [warehouse, req.session.user.id]);
      } else {
        await conn.query('INSERT INTO warehouse (AccountID, Items, Money, pw) VALUES (?, ?, 0, 0)', [req.session.user.id, warehouse]);
      }
      const newBalance = balance - total;
      await conn.query('UPDATE web_coin_wallet SET balance = ? WHERE account_id = ?', [newBalance, req.session.user.id]);
      const [orderResult] = await conn.query('INSERT INTO web_shop_orders (account_id, total_coins) VALUES (?, ?)', [req.session.user.id, total]);
      for (const product of products) {
        const qty = quantities.get(Number(product.id));
        await conn.query(
          'INSERT INTO web_shop_order_items (order_id, product_id, name, quantity, unit_price, item_snapshot) VALUES (?, ?, ?, ?, ?, ?)',
          [orderResult.insertId, product.id, product.name, qty, product.price_coins, JSON.stringify(product)]
        );
      }
      await conn.query(
        'INSERT INTO web_coin_ledger (account_id, delta, balance_after, reason, reference_type, reference_id) VALUES (?, ?, ?, ?, ?, ?)',
        [req.session.user.id, -total, newBalance, `Compra de itens #${orderResult.insertId}`, 'shop', orderResult.insertId]
      );
      await conn.commit();
      return res.redirect(`/shop?ok=${encodeURIComponent(`Compra #${orderResult.insertId} entregue no seu baú.`)}`);
    } catch (err) {
      await conn.rollback();
      return fail(err.message || 'Não foi possível concluir a compra.');
    } finally { conn.release(); }
  });

  app.get('/shop/coins', requireUser, async (req, res) => {
    const [[settings], [walletRows], [orders]] = await Promise.all([
      pool.query('SELECT pix_key, pix_name, pix_city, coin_price, sales_enabled FROM web_shop_settings WHERE id = 1'),
      pool.query('SELECT balance FROM web_coin_wallet WHERE account_id = ? LIMIT 1', [req.session.user.id]),
      pool.query('SELECT id, coins, amount_brl, status, created_at, reviewed_at FROM web_coin_orders WHERE account_id = ? ORDER BY id DESC LIMIT 30', [req.session.user.id])
    ]);
    res.render('shop_coins', { settings: settings[0], balance: Number(walletRows[0]?.balance || 0), orders, csrf: csrf(req), ...noticeFromQuery(req), page: 'shop', pageTitle: 'MuZeus - Comprar coins' });
  });

  app.post('/shop/coins/create', requireUser, async (req, res) => {
    if (!validCsrf(req)) return res.sendStatus(403);
    const coins = Number(req.body.coins);
    if (!Number.isInteger(coins) || coins < 10 || coins > 1000000) return res.redirect('/shop/coins?err=Quantidade de coins inválida.');
    const [rows] = await pool.query('SELECT * FROM web_shop_settings WHERE id = 1');
    const settings = rows[0];
    if (!settings?.sales_enabled || !settings.pix_key || !settings.pix_name || Number(settings.coin_price) <= 0) return res.redirect('/shop/coins?err=A compra por PIX ainda não foi configurada.');
    const amount = Number((coins * Number(settings.coin_price)).toFixed(2));
    const [result] = await pool.query(
      'INSERT INTO web_coin_orders (account_id, coins, amount_brl, pix_key, pix_name, pix_city) VALUES (?, ?, ?, ?, ?, ?)',
      [req.session.user.id, coins, amount, settings.pix_key, settings.pix_name, settings.pix_city]
    );
    return res.redirect(`/shop/coins/${result.insertId}/pay`);
  });

  app.get('/shop/coins/:id/pay', requireUser, async (req, res) => {
    const [rows] = await pool.query('SELECT * FROM web_coin_orders WHERE id = ? AND account_id = ? LIMIT 1', [req.params.id, req.session.user.id]);
    if (!rows[0]) return res.redirect('/shop/coins?err=Pedido não encontrado.');
    const order = rows[0];
    if (!['awaiting_proof', 'pending'].includes(order.status)) return res.redirect('/shop/coins');
    const pixPayload = buildPixPayload({ key: order.pix_key, name: order.pix_name, city: order.pix_city, amount: order.amount_brl, txid: `MZ${order.id}` });
    const qrCode = await QRCode.toDataURL(pixPayload, { width: 340, margin: 1, color: { dark: '#080808', light: '#ffffff' } });
    res.render('shop_pix', { order, pixPayload, qrCode, csrf: csrf(req), ...noticeFromQuery(req), page: 'shop', pageTitle: `MuZeus - PIX #${order.id}` });
  });

  app.post('/shop/coins/:id/proof', requireUser, async (req, res) => {
    if (!validCsrf(req)) return res.sendStatus(403);
    const proof = parseProof(req.body.proof_data);
    if (!proof.ok) return res.redirect(`/shop/coins/${req.params.id}/pay?err=${encodeURIComponent(proof.error)}`);
    const [result] = await pool.query(
      `UPDATE web_coin_orders SET proof_mime = ?, proof_data = ?, status = 'pending'
       WHERE id = ? AND account_id = ? AND status = 'awaiting_proof'`,
      [proof.mime, proof.data, req.params.id, req.session.user.id]
    );
    if (!result.affectedRows) return res.redirect('/shop/coins?err=Esse pedido não aceita outro comprovante.');
    return res.redirect('/shop/coins?ok=Comprovante enviado. Aguarde a aprovação do administrador.');
  });

  app.get('/admin/shop', requireAdmin, requireAdminPasswordChange, async (req, res) => {
    const [[settings], [products], [coinOrders], [shopOrders]] = await Promise.all([
      pool.query('SELECT * FROM web_shop_settings WHERE id = 1'),
      pool.query(`SELECT p.*, i.product_id IS NOT NULL AS has_custom_image
        FROM web_shop_products p LEFT JOIN web_shop_product_images i ON i.product_id = p.id
        ORDER BY p.active DESC, p.category, p.sort_order, p.id`),
      pool.query(`SELECT id, account_id, coins, amount_brl, status, proof_data IS NOT NULL AS has_proof, reviewed_by, reviewed_at, created_at
                  FROM web_coin_orders ORDER BY FIELD(status, 'pending', 'awaiting_proof', 'approved', 'rejected'), id DESC LIMIT 100`),
      pool.query('SELECT id, account_id, total_coins, status, created_at FROM web_shop_orders ORDER BY id DESC LIMIT 50')
    ]);
    const { defs } = await buildItemCatalog(getItemDefs);
    res.render('admin_shop', { settings: settings[0], products: products.map(enrichProduct), coinOrders, shopOrders, itemDefs: defs.sort((a, b) => a.section - b.section || a.index - b.index), csrf: csrf(req), ...noticeFromQuery(req) });
  });

  app.post('/admin/shop/settings', requireAdmin, requireAdminPasswordChange, async (req, res) => {
    if (!validCsrf(req)) return res.sendStatus(403);
    const pixKey = String(req.body.pix_key || '').trim().slice(0, 160);
    const pixName = String(req.body.pix_name || '').trim().slice(0, 80);
    const pixCity = pixText(req.body.pix_city || 'SAO PAULO', 40);
    const coinPrice = Number(req.body.coin_price);
    if (!Number.isFinite(coinPrice) || coinPrice <= 0 || coinPrice > 10000) return res.redirect('/admin/shop?err=Valor do coin inválido.');
    await pool.query('UPDATE web_shop_settings SET pix_key = ?, pix_name = ?, pix_city = ?, coin_price = ?, sales_enabled = ? WHERE id = 1', [pixKey, pixName, pixCity, coinPrice, req.body.sales_enabled ? 1 : 0]);
    return res.redirect('/admin/shop?ok=Configuração do PIX salva.');
  });

  app.post('/admin/shop/products/save', requireAdmin, requireAdminPasswordChange, async (req, res) => {
    if (!validCsrf(req)) return res.sendStatus(403);
    const id = Number(req.body.id || 0);
    const [sectionText, indexText] = String(req.body.item_code || '').split(':');
    const section = Number(sectionText); const index = Number(indexText);
    const { map } = await buildItemCatalog(getItemDefs);
    const def = map.get(itemKey(section, index));
    if (!def) return res.redirect('/admin/shop?err=Esse item não existe na configuração atual do jogo.');
    const bundle = req.body.complete_set ? completeSetItems(map, index) : [];
    if (req.body.complete_set && (section < 7 || section > 11 || bundle.length < 4)) return res.redirect('/admin/shop?err=Para um set completo, escolha uma peça de set válida.');
    const name = String(req.body.name || def.name).trim().slice(0, 100);
    const category = String(req.body.category || 'Outros').trim().slice(0, 50);
    const price = Number(req.body.price_coins);
    const level = Number(req.body.item_level || 0); const add = Number(req.body.option_add || 0); const excellent = Number(req.body.excellent || 0);
    if (!name || !category || !Number.isInteger(price) || price < 1 || price > 100000000 || !Number.isInteger(level) || level < 0 || level > 15 || !Number.isInteger(add) || add < 0 || add > 7 || !Number.isInteger(excellent) || excellent < 0 || excellent > 63) return res.redirect('/admin/shop?err=Dados do produto inválidos.');
    const uploadedImage = req.body.image_data ? parseProductImage(req.body.image_data) : null;
    if (uploadedImage && !uploadedImage.ok) return res.redirect(`/admin/shop?err=${encodeURIComponent(uploadedImage.error)}`);
    const productSection = bundle.length ? 8 : section;
    const params = [name, category, productSection, index, bundle.length ? JSON.stringify(bundle) : null, level, req.body.has_skill ? 1 : 0, req.body.has_luck ? 1 : 0, add, excellent, price, imageFor(productSection, index), req.body.active ? 1 : 0, Number(req.body.sort_order || 0)];
    let productId = id;
    if (id > 0) {
      await pool.query(`UPDATE web_shop_products SET name=?, category=?, section=?, item_index=?, bundle_items=?, item_level=?, has_skill=?, has_luck=?, option_add=?, excellent=?, price_coins=?, image_url=?, active=?, sort_order=? WHERE id=?`, [...params, id]);
    } else {
      const [result] = await pool.query(`INSERT INTO web_shop_products (name, category, section, item_index, bundle_items, item_level, has_skill, has_luck, option_add, excellent, price_coins, image_url, active, sort_order) VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?)`, params);
      productId = Number(result.insertId);
    }
    if (req.body.remove_image) await pool.query('DELETE FROM web_shop_product_images WHERE product_id = ?', [productId]);
    if (uploadedImage?.ok) await pool.query(
      `INSERT INTO web_shop_product_images (product_id, image_mime, image_data) VALUES (?, ?, ?)
       ON DUPLICATE KEY UPDATE image_mime=VALUES(image_mime), image_data=VALUES(image_data)`,
      [productId, uploadedImage.mime, uploadedImage.data]
    );
    return res.redirect('/admin/shop?ok=Produto salvo.');
  });

  app.post('/admin/shop/products/:id/toggle', requireAdmin, requireAdminPasswordChange, async (req, res) => {
    if (!validCsrf(req)) return res.sendStatus(403);
    await pool.query('UPDATE web_shop_products SET active = IF(active = 1, 0, 1) WHERE id = ?', [req.params.id]);
    return res.redirect('/admin/shop?ok=Visibilidade do produto atualizada.');
  });

  app.get('/admin/shop/coin-orders/:id/proof', requireAdmin, requireAdminPasswordChange, async (req, res) => {
    const [rows] = await pool.query('SELECT proof_mime, proof_data FROM web_coin_orders WHERE id = ? LIMIT 1', [req.params.id]);
    if (!rows[0]?.proof_data) return res.sendStatus(404);
    res.type(rows[0].proof_mime || 'application/octet-stream');
    res.set('Content-Disposition', `inline; filename="comprovante-${Number(req.params.id)}"`);
    return res.send(rows[0].proof_data);
  });

  app.post('/admin/shop/coin-orders/:id/approve', requireAdmin, requireAdminPasswordChange, async (req, res) => {
    if (!validCsrf(req)) return res.sendStatus(403);
    const conn = await pool.getConnection();
    try {
      await conn.beginTransaction();
      const [rows] = await conn.query('SELECT * FROM web_coin_orders WHERE id = ? FOR UPDATE', [req.params.id]);
      const order = rows[0];
      if (!order || order.status !== 'pending' || !order.proof_data) throw new Error('O pedido não está aguardando aprovação.');
      await conn.query('INSERT IGNORE INTO web_coin_wallet (account_id) VALUES (?)', [order.account_id]);
      const [walletRows] = await conn.query('SELECT balance FROM web_coin_wallet WHERE account_id = ? FOR UPDATE', [order.account_id]);
      const newBalance = Number(walletRows[0]?.balance || 0) + Number(order.coins);
      await conn.query('UPDATE web_coin_wallet SET balance = ? WHERE account_id = ?', [newBalance, order.account_id]);
      await conn.query('INSERT INTO web_coin_ledger (account_id, delta, balance_after, reason, reference_type, reference_id) VALUES (?, ?, ?, ?, ?, ?)', [order.account_id, order.coins, newBalance, `PIX aprovado #${order.id}`, 'pix', order.id]);
      await conn.query("UPDATE web_coin_orders SET status='approved', reviewed_by=?, reviewed_at=NOW() WHERE id=?", [req.session.admin.username || 'admin', order.id]);
      await conn.commit();
      return res.redirect('/admin/shop?ok=Pagamento aprovado e coins liberados.');
    } catch (err) {
      await conn.rollback();
      return res.redirect(`/admin/shop?err=${encodeURIComponent(err.message)}`);
    } finally { conn.release(); }
  });

  app.post('/admin/shop/coin-orders/:id/reject', requireAdmin, requireAdminPasswordChange, async (req, res) => {
    if (!validCsrf(req)) return res.sendStatus(403);
    const [result] = await pool.query("UPDATE web_coin_orders SET status='rejected', reviewed_by=?, reviewed_at=NOW() WHERE id=? AND status IN ('pending','awaiting_proof')", [req.session.admin.username || 'admin', req.params.id]);
    return res.redirect(`/admin/shop?${result.affectedRows ? 'ok=Pedido rejeitado.' : 'err=O pedido já foi finalizado.'}`);
  });
}

module.exports = {
  buildItemCatalog, buildPixPayload, decodeItem, encodeItem, ensureShopSchema,
  findWarehouseSlot, imageFor, normalizeBundle, parseProductImage, productItems, registerShop, warehouseOccupancy
};
