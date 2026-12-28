(function () {
  'use strict';
  var coins = document.getElementById('coins');
  var estimate = document.getElementById('coin-estimate');
  function updateEstimate() {
    if (!coins || !estimate) return;
    var value = Math.max(0, Number(coins.value || 0) * Number(estimate.dataset.price || 0));
    estimate.textContent = value.toLocaleString('pt-BR', { style: 'currency', currency: 'BRL' });
  }
  if (coins) {
    coins.addEventListener('input', updateEstimate);
    document.querySelectorAll('[data-coins]').forEach(function (button) {
      button.addEventListener('click', function () { coins.value = button.dataset.coins; updateEstimate(); });
    });
    updateEstimate();
  }

  var copyButton = document.getElementById('copy-pix');
  var pixPayload = document.getElementById('pix-payload');
  if (copyButton && pixPayload) copyButton.addEventListener('click', function () {
    navigator.clipboard.writeText(pixPayload.value).then(function () {
      copyButton.textContent = 'Copiado'; setTimeout(function () { copyButton.textContent = 'Copiar'; }, 1800);
    });
  });

  var proofFile = document.getElementById('proof-file');
  var proofData = document.getElementById('proof-data');
  var proofStatus = document.getElementById('proof-status');
  var proofForm = document.getElementById('proof-form');
  var allowed = ['image/png', 'image/jpeg', 'image/webp', 'application/pdf'];
  if (proofFile) proofFile.addEventListener('change', function () {
    proofData.value = '';
    var file = proofFile.files && proofFile.files[0];
    if (!file) { proofStatus.textContent = 'Nenhum arquivo selecionado.'; return; }
    if (allowed.indexOf(file.type) === -1 || file.size > 5 * 1024 * 1024) {
      proofFile.value = ''; proofStatus.textContent = 'Arquivo inválido ou maior que 5 MB.'; return;
    }
    proofStatus.textContent = 'Preparando ' + file.name + '...';
    var reader = new FileReader();
    reader.onload = function () { proofData.value = reader.result; proofStatus.textContent = file.name + ' pronto para envio.'; };
    reader.onerror = function () { proofStatus.textContent = 'Não foi possível ler o arquivo.'; };
    reader.readAsDataURL(file);
  });
  if (proofForm) proofForm.addEventListener('submit', function (event) {
    if (!proofData.value) { event.preventDefault(); alert('Aguarde o comprovante terminar de carregar.'); }
  });
})();
