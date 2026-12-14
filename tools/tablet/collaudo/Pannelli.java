import it.melchior.prizrak.tablet.*;
import kotlin.Unit;
import java.util.Arrays;
import java.util.concurrent.*;
import java.util.Scanner;

class Pannelli {
    public static void main(String[] args) throws Exception {
        Scanner input = new Scanner(System.in);
        String sha = input.nextLine(), pin = input.nextLine();
        long[] tempi = new long[100];
        for (int sessione=0; sessione<2; ++sessione) {
            var coda = new LinkedBlockingQueue<Quadro>();
            Collegamento[] c = new Collegamento[1];
            c[0] = new Collegamento("127.0.0.1", sha, pin,
                (host,hash)->{throw new AssertionError("Impronta inattesa");},
                ()->{var q=c[0].getQuadro(); if(q!=null) coda.offer(q); return Unit.INSTANCE;},
                (msg,retry)->{System.err.println(msg); return Unit.INSTANCE;});
            c[0].avvia();
            try {
                for (int n=0; n<=50; ++n) {
                    int i=sessione*50+n;
                    long limite=System.nanoTime()+TimeUnit.SECONDS.toNanos(5);
                    while (true) {
                        var q=coda.poll(limite-System.nanoTime(),TimeUnit.NANOSECONDS);
                        if(q==null || System.nanoTime()>limite) throw new AssertionError("Conferma mancante "+i);
                        if(q.getUltimo()>n) throw new AssertionError("Conferma inattesa");
                        if(q.getStato()==2 && q.getUltimo()==n) break;
                    }
                    if(n>0) tempi[i-1]=System.nanoTime()-tempi[i-1];
                    if(n==50) break;
                    Thread.sleep(110);
                    var quadro=c[0].getQuadro();
                    tempi[i]=System.nanoTime();
                    c[0].tocco(quadro,i%2,i%2==1 ? 9 : 1-(i/2)%2);
                }
            } finally { c[0].chiudi(); }
            Thread.sleep(500);
        }
        Arrays.sort(tempi);
        System.out.printf("100 conferme, mediana %.2f ms, p95 %.2f ms%n",
            (tempi[49]+tempi[50])/2e6,tempi[94]/1e6);
    }
}
