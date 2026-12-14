import it.melchior.prizrak.tablet.*;
import kotlin.Unit;
import java.util.concurrent.*;
class Prova {
 public static void main(String[] args) throws Exception {
  String sha=args[0];
  for(int n=0;n<5;n++){
   int i=n;
   var esito=new CompletableFuture<String>();
   Collegamento[] c=new Collegamento[1];
   c[0]=new Collegamento("127.0.0.1",i==0?null:i==1?"00":sha,i==0?null:"012345",
    (pc,hash)->{esito.complete(hash);return Unit.INSTANCE;},
    ()->{
      var q=c[0].getQuadro();
      if(q.getPixel()[0]!=0xff010203 || q.getPixel()[26880]!=0xff040506)esito.complete("palette errata");
      if(q.getUltimo()==1)esito.complete("ok");
      else c[0].tocco(q,1,9);
      return Unit.INSTANCE;
    },(msg,retry)->{esito.complete(msg);return Unit.INSTANCE;});
   c[0].avvia();
   try {
    String r=esito.get(7,TimeUnit.SECONDS);
    System.out.println(r);
    if(!r.startsWith(new String[]{sha,"Certificato cambiato","Accesso negato","ok","ok"}[i]))throw new AssertionError(r);
   }finally{c[0].chiudi();}
  }
 }
}
