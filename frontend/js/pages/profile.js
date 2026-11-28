(function () {
  if (!TX.layout.init()) return;
  const $ = TX.$, user = TX.auth.get();
  $('#uname').textContent = user.username || '';
  $('#accid').textContent = 'Account ID: ' + (user.accountId || '-');
  const profileKey = 'tradex-profile-' + (user.accountId || user.username);
  try {
    const details = JSON.parse(localStorage.getItem(profileKey) || '{}');
    $('#pname').value = details.name || '';
    $('#pemail').value = details.email || '';
    $('#pphone').value = details.phone || '';
  } catch (e) {
    TX.toast('Could not load saved contact details', 'err');
  }

  $('#saveProfile').onclick = () => {
    const email = $('#pemail');
    if (!email.checkValidity()) {
      email.reportValidity();
      return;
    }
    try {
      localStorage.setItem(profileKey, JSON.stringify({
        name: $('#pname').value.trim(),
        email: email.value.trim(),
        phone: $('#pphone').value.trim(),
      }));
      TX.toast('Contact details saved on this browser');
    } catch (e) {
      TX.toast('Could not save contact details', 'err');
    }
  };

  $('#upd').onclick = async () => {
    const e = TX.validate.password($('#newp').value);
    if (e) return TX.toast(e, 'err');
    $('#upd').disabled = true;
    try {
      await TX.changePassword($('#oldp').value, $('#newp').value);
      TX.toast('Password updated');
      $('#oldp').value = ''; $('#newp').value = '';
    } catch (x) {
      TX.toast(x.message, 'err');
    } finally {
      $('#upd').disabled = false;
    }
  };
  $('#logout2').onclick = () => TX.auth.logout();

  // Trading summary card
  async function loadSummary() {
    try {
      const [port, ords, trds] = await Promise.all([
        TX.getPortfolio(),
        TX.getOrders(),
        TX.getTrades({})
      ]);
      const F = TX.fmt;
      const last = (trds && trds.length) ? trds[0] : null;
      const lastDesc = last
        ? `${last.side} ${F.qty(last.qty)} ${TX.esc(last.symbol)} @ ${F.price(last.price)} (${F.time(last.ts)})`
        : 'None yet';
      const row = (k, v) => `<div class="rw" style="display:flex;justify-content:space-between;padding:6px 0;border-bottom:1px solid var(--border)"><span class="muted">${k}</span><b>${v}</b></div>`;
      $('#profSummary').innerHTML =
        row('Cash balance', F.money(port.cash != null ? port.cash : 0)) +
        row('Portfolio value', F.money(port.value != null ? port.value : 0)) +
        row('Open orders', F.qty((ords || []).length)) +
        row('Executed trades', F.qty((trds || []).length)) +
        row('Last trade', lastDesc);
    } catch (err) {
      $('#profSummary').innerHTML = '<div class="muted">Summary unavailable: ' + TX.esc(err.message) + '</div>';
    }
  }
  loadSummary();
})();
