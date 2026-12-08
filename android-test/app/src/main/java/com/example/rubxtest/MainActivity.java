package com.example.rubxtest;

import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.widget.LinearLayout;
import android.widget.TextView;

import androidx.appcompat.app.AppCompatActivity;

public class MainActivity extends AppCompatActivity {

    private TextView statusText;
    private TextView summaryText;
    private LinearLayout resultsContainer;
    private int passed = 0;
    private int failed = 0;
    private int blocked = 0;

    static {
        System.loadLibrary("native_test");
    }

    // Native test methods - each returns a result string
    public static native String testJniOnLoad();
    public static native String testJniVersion();
    public static native String testJvmThread();
    public static native String testNativeToJava();
    public static native String testExceptionHandling();
    public static native String testRegisterNatives();
    public static native String testLuauVM();
    public static native String getTestSummary();

    // Java methods called from native code
    public static String javaEcho(String input) {
        return "echo: " + input;
    }

    public static void javaThrowException() {
        throw new RuntimeException("Test exception from Java");
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);

        statusText = findViewById(R.id.status);
        summaryText = findViewById(R.id.summary);
        resultsContainer = findViewById(R.id.test_results);

        // Run tests on a background thread
        new Thread(() -> {
            // Trigger all native tests
            String r1 = testJniOnLoad();
            String r2 = testJniVersion();
            String r3 = testJvmThread();
            String r4 = testNativeToJava();
            String r5 = testExceptionHandling();
            String r6 = testRegisterNatives();
            String r7 = testLuauVM();

            // Update UI on main thread
            new Handler(Looper.getMainLooper()).post(() -> {
                addResult("JNI_OnLoad Invocation", r1);
                addResult("JNI Version Negotiation", r2);
                addResult("JavaVM Thread Attach/Detach", r3);
                addResult("Native-to-Java Method Call", r4);
                addResult("Exception Handling", r5);
                addResult("RegisterNatives", r6);
                addResult("Luau VM Creation/Execution", r7);

                statusText.setText("All tests completed");
                summaryText.setText(getTestSummary());
            });
        }).start();
    }

    private void addResult(String name, String result) {
        TextView tv = new TextView(this);
        tv.setText(name + ": " + result);
        tv.setTextSize(16);
        tv.setPadding(0, 8, 0, 8);
        if (result.contains("PASS")) {
            tv.setTextColor(0xFF00AA00);
            passed++;
        } else if (result.contains("FAIL")) {
            tv.setTextColor(0xFFCC0000);
            failed++;
        } else {
            tv.setTextColor(0xFFFFAA00);
            blocked++;
        }
        resultsContainer.addView(tv);
    }
}
