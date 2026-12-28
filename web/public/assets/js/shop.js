(function () {
  'use strict';

  var storageKey = 'muzeus-shop-cart-v1';
  var cartItems = document.getElementById('cart-items');
  var cartCount = document.getElementById('cart-count');
  var cartTotal = document.getElementById('cart-total');
  var cartJson = document.getElementById('cart-json');
  var cartForm = document.getElementById('cart-form');
  document.querySelectorAll('[data-category]').forEach(function (button) {
    button.addEventListener('click', function () {
      document.querySelectorAll('[data-category]').forEach(function (candidate) { candidate.classList.remove('active'); });
      button.classList.add('active');
      document.querySelectorAll('[data-product-card]').forEach(function (card) {
        card.hidden = button.dataset.category !== 'all' && card.dataset.category !== button.dataset.category;
      });
    });
  });
  if (!cartItems || !cartCount || !cartTotal || !cartJson || !cartForm) return;

  function loadCart() {
    try {
      var parsed = JSON.parse(localStorage.getItem(storageKey) || '[]');
      return Array.isArray(parsed) ? parsed.filter(function (item) {
        return Number.isInteger(Number(item.id)) && Number(item.qty) > 0;
      }) : [];
    } catch (_) { return []; }
  }

  var cart = loadCart();
  function formatCoins(value) { return Number(value || 0).toLocaleString('pt-BR') + ' coins'; }
  function saveCart() { localStorage.setItem(storageKey, JSON.stringify(cart)); }

  function renderCart() {
    var quantity = cart.reduce(function (sum, item) { return sum + item.qty; }, 0);
    var total = cart.reduce(function (sum, item) { return sum + item.price * item.qty; }, 0);
    cartCount.textContent = String(quantity);
    cartTotal.textContent = formatCoins(total);
    cartJson.value = JSON.stringify(cart.map(function (item) { return { id: item.id, qty: item.qty }; }));
    if (!cart.length) {
      cartItems.innerHTML = '<p class="empty-cart">Seu carrinho está vazio.</p>';
      return;
    }
    cartItems.innerHTML = cart.map(function (item) {
      return '<div class="cart-line" data-cart-id="' + item.id + '">' +
        '<img src="' + item.image + '" alt="">' +
        '<div><strong>' + item.name + '</strong><small>' + formatCoins(item.price) + '</small></div>' +
        '<div class="cart-quantity"><button type="button" data-cart-action="minus" aria-label="Diminuir">−</button><span>' + item.qty + '</span><button type="button" data-cart-action="plus" aria-label="Aumentar">+</button></div>' +
        '<button type="button" class="cart-remove" data-cart-action="remove" aria-label="Remover">×</button>' +
      '</div>';
    }).join('');
  }

  document.querySelectorAll('[data-add-product]').forEach(function (button) {
    button.addEventListener('click', function () {
      var id = Number(button.dataset.id);
      var current = cart.find(function (item) { return item.id === id; });
      if (current) current.qty = Math.min(10, current.qty + 1);
      else cart.push({ id: id, qty: 1, name: button.dataset.name, price: Number(button.dataset.price), image: button.dataset.image });
      saveCart(); renderCart();
    });
  });

  cartItems.addEventListener('click', function (event) {
    var action = event.target.dataset.cartAction;
    if (!action) return;
    var line = event.target.closest('[data-cart-id]');
    var item = line && cart.find(function (candidate) { return candidate.id === Number(line.dataset.cartId); });
    if (!item) return;
    if (action === 'plus') item.qty = Math.min(10, item.qty + 1);
    if (action === 'minus') item.qty = Math.max(1, item.qty - 1);
    if (action === 'remove') cart = cart.filter(function (candidate) { return candidate.id !== item.id; });
    saveCart(); renderCart();
  });

  cartForm.addEventListener('submit', function (event) {
    if (!cart.length) { event.preventDefault(); alert('Adicione pelo menos um item ao carrinho.'); return; }
    if (!confirm('Confirmar a compra e entregar os itens no seu baú?')) event.preventDefault();
  });
  renderCart();
})();
