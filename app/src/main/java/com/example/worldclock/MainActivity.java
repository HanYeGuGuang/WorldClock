package com.example.worldclock;

import android.app.Activity;
import android.graphics.Color;
import android.graphics.Typeface;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.Gravity;
import android.view.View;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Date;
import java.util.List;
import java.util.Locale;
import java.util.TimeZone;

/**
 * 纯本地世界时钟:不联网、无需任何权限。
 * 使用手机系统时间 + 内置时区数据库(IANA)计算各城市当前时间,每秒刷新。
 */
public class MainActivity extends Activity {

    private static final String[][] CITIES = {
            {"北京", "Asia/Shanghai"},
            {"东京", "Asia/Tokyo"},
            {"首尔", "Asia/Seoul"},
            {"新加坡", "Asia/Singapore"},
            {"迪拜", "Asia/Dubai"},
            {"莫斯科", "Europe/Moscow"},
            {"伦敦", "Europe/London"},
            {"巴黎", "Europe/Paris"},
            {"纽约", "America/New_York"},
            {"芝加哥", "America/Chicago"},
            {"洛杉矶", "America/Los_Angeles"},
            {"悉尼", "Australia/Sydney"},
            {"奥克兰", "Pacific/Auckland"},
    };

    private final Handler handler = new Handler(Looper.getMainLooper());
    private final List<Row> rows = new ArrayList<>();
    private TextView localTimeView;
    private TextView localDateView;

    private static class Row {
        TimeZone tz;
        SimpleDateFormat timeFmt;
        SimpleDateFormat dateFmt;
        TextView time;
        TextView date;
    }

    private final Runnable ticker = new Runnable() {
        @Override
        public void run() {
            refresh();
            // 对齐到下一个整秒,避免秒数跳动不均
            long now = System.currentTimeMillis();
            handler.postDelayed(this, 1000 - (now % 1000));
        }
    };

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        buildUi();
    }

    @Override
    protected void onResume() {
        super.onResume();
        handler.post(ticker);
    }

    @Override
    protected void onPause() {
        super.onPause();
        handler.removeCallbacks(ticker);
    }

    private int dp(int v) {
        return (int) (v * getResources().getDisplayMetrics().density + 0.5f);
    }

    private void buildUi() {
        ScrollView scroll = new ScrollView(this);
        scroll.setBackgroundColor(Color.parseColor("#121418"));

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setPadding(dp(20), dp(40), dp(20), dp(24));
        scroll.addView(root);

        // 本机时间(大号)
        TextView label = text("本机时间", 14, "#8A93A6", false);
        root.addView(label);

        localTimeView = text("--:--:--", 52, "#FFFFFF", true);
        root.addView(localTimeView);

        localDateView = text("", 15, "#8A93A6", false);
        localDateView.setPadding(0, 0, 0, dp(24));
        root.addView(localDateView);

        // 城市列表
        for (String[] c : CITIES) {
            root.addView(buildRow(c[0], c[1]));
        }

        setContentView(scroll);
    }

    private View buildRow(String city, String zoneId) {
        Row r = new Row();
        r.tz = TimeZone.getTimeZone(zoneId);
        r.timeFmt = new SimpleDateFormat("HH:mm:ss", Locale.getDefault());
        r.timeFmt.setTimeZone(r.tz);
        r.dateFmt = new SimpleDateFormat("M月d日 EEE", Locale.getDefault());
        r.dateFmt.setTimeZone(r.tz);

        LinearLayout row = new LinearLayout(this);
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.CENTER_VERTICAL);
        row.setBackgroundColor(Color.parseColor("#1C2028"));
        row.setPadding(dp(16), dp(14), dp(16), dp(14));
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT,
                LinearLayout.LayoutParams.WRAP_CONTENT);
        lp.bottomMargin = dp(10);
        row.setLayoutParams(lp);

        LinearLayout left = new LinearLayout(this);
        left.setOrientation(LinearLayout.VERTICAL);
        left.setLayoutParams(new LinearLayout.LayoutParams(0,
                LinearLayout.LayoutParams.WRAP_CONTENT, 1f));
        left.addView(text(city, 18, "#FFFFFF", false));
        r.date = text("", 13, "#8A93A6", false);
        left.addView(r.date);
        row.addView(left);

        r.time = text("", 26, "#FFFFFF", true);
        row.addView(r.time);

        rows.add(r);
        return row;
    }

    private TextView text(String s, int sp, String color, boolean mono) {
        TextView t = new TextView(this);
        t.setText(s);
        t.setTextSize(sp);
        t.setTextColor(Color.parseColor(color));
        if (mono) t.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        return t;
    }

    private void refresh() {
        Date now = new Date(); // 系统时钟,UTC 毫秒
        SimpleDateFormat lt = new SimpleDateFormat("HH:mm:ss", Locale.getDefault());
        SimpleDateFormat ld = new SimpleDateFormat("yyyy年M月d日 EEEE", Locale.getDefault());
        localTimeView.setText(lt.format(now));
        localDateView.setText(ld.format(now) + "  " + TimeZone.getDefault().getID());

        for (Row r : rows) {
            r.time.setText(r.timeFmt.format(now));
            r.date.setText(r.dateFmt.format(now) + "  " + offset(r.tz, now));
        }
    }

    private static String offset(TimeZone tz, Date d) {
        int mins = tz.getOffset(d.getTime()) / 60000;
        char sign = mins >= 0 ? '+' : '-';
        mins = Math.abs(mins);
        return String.format(Locale.US, "UTC%c%02d:%02d", sign, mins / 60, mins % 60);
    }
}
