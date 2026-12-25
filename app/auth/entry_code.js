// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0
// Six digits, typed, pasted or filled in from the mail, go on by themselves, once.
(function(){
  var field=document.getElementById('entry-code'),tried='';
  field.addEventListener('input',function(){
    var code=field.value.replace(/[^0-9]/g,'');
    if(code.length===6&&code!==tried){tried=code;field.form.requestSubmit();}
  });
})();
