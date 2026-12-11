package de.edremix.goal;

import java.util.regex.Matcher;
import java.util.regex.Pattern;

// RL_SESSION is ephemeral; never persist it, put it in a report or log its key.
final class AchievementSessionPolicy {
    private static final Pattern SESSION=Pattern.compile("tcp:([0-9]{1,5}):([0-9a-f]{32})");
    static String validated(String raw) {
        if(raw==null||raw.length()>160)return "";
        Matcher match=SESSION.matcher(raw);
        if(!match.matches())return "";
        int port=Integer.parseInt(match.group(1));
        return port>0&&port<=65535?raw:"";
    }
}
