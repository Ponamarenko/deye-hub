(function(){
  if(!window.Shell) return;
  function call(method,args){
    try { return window.Shell.call(method, JSON.stringify(args||[])); }
    catch(e){ return null; }
  }
  window.Native = new Proxy({}, {
    get: function(target, prop){
      if(typeof prop !== 'string') return undefined;
      return function(){
        var res = call(prop, Array.prototype.slice.call(arguments));
        try {
          var json = JSON.parse(res);
          if(prop === 'roleAccess' && window.onRoleAccess) window.onRoleAccess(json);
          if(prop === 'unlockExpert' && window.onExpertAccess) window.onExpertAccess(json);
        } catch(e){}
        return res;
      };
    }
  });
})();
