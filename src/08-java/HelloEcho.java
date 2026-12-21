import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;
import java.util.concurrent.*;

public class HelloEcho {
    private static final InetAddress LOCAL = InetAddress.getLoopbackAddress();

    static String response(String request) {
        if (request.equals("HELLO")) return "Hello, client!";
        if (request.startsWith("ECHO ")) return request.substring(5);
        if (request.equals("QUIT")) return "Bye";
        return "Use HELLO, ECHO <text> or QUIT";
    }

    static BufferedReader input(Socket socket) throws IOException {
        return new BufferedReader(new InputStreamReader(socket.getInputStream(), StandardCharsets.UTF_8));
    }

    static PrintWriter output(Socket socket) throws IOException {
        return new PrintWriter(socket.getOutputStream(), true, StandardCharsets.UTF_8);
    }

    static void serve(ServerSocket listener) throws IOException {
        try (Socket client = listener.accept();
             BufferedReader in = input(client);
             PrintWriter out = output(client)) {
            client.setSoTimeout(10000);
            String request;
            while ((request = in.readLine()) != null) {
                out.println(response(request));
                if (request.equals("QUIT")) break;
            }
        }
    }

    static void testClient(int port) throws IOException {
        String[][] cases = {
            {"HELLO", "Hello, client!"},
            {"ECHO Computer Networks", "Computer Networks"},
            {"ECHO నమస్కారం", "నమస్కారం"},
            {"ECHO ", ""},
            {"ECHO   spacing", "  spacing"},
            {"HI", "Use HELLO, ECHO <text> or QUIT"},
            {"QUIT", "Bye"}
        };
        try (Socket socket = new Socket(LOCAL, port);
             BufferedReader in = input(socket);
             PrintWriter out = output(socket)) {
            socket.setSoTimeout(5000);
            for (String[] pair : cases) {
                out.println(pair[0]);
                String reply = in.readLine();
                if (!pair[1].equals(reply)) throw new AssertionError(pair[0]);
                System.out.printf("PASS   [%s] -> [%s]%n", pair[0], reply);
            }
            if (in.readLine() != null) throw new AssertionError("connection stayed open");
            System.out.println("PASS   EOF after QUIT");
        }
    }

    public static void main(String[] args) throws Exception {
        if (args.length == 2 && args[0].equals("client")) {
            testClient(Integer.parseInt(args[1]));
            return;
        }
        int port = args.length == 2 ? Integer.parseInt(args[1]) : 0;
        try (ServerSocket server = new ServerSocket(port, 1, LOCAL)) {
            System.out.println("Listening on loopback port " + server.getLocalPort());
            if (args.length == 2 && args[0].equals("server")) {
                serve(server);
                return;
            }
            server.setSoTimeout(5000);
            FutureTask<Void> worker = new FutureTask<>(() -> { serve(server); return null; });
            new Thread(worker, "echo-server").start();
            testClient(server.getLocalPort());
            worker.get(10, TimeUnit.SECONDS);
        }
    }
}
