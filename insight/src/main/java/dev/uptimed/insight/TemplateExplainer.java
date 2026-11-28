package dev.uptimed.insight;

import com.fasterxml.jackson.databind.JsonNode;
import org.springframework.stereotype.Component;

/** Deterministic fallback used when no LLM key is configured or the LLM call fails. */
@Component
public class TemplateExplainer implements Explainer {

    @Override
    public String explain(JsonNode event) {
        String type = event.path("type").asText("");
        String target = event.path("target").asText("the monitored service");
        JsonNode check = event.path("check");
        String error = check.path("error").asText("");
        int code = check.path("http_code").asInt(0);
        String lower = error.toLowerCase();

        if ("tls".equals(type)) {
            return "The SSL certificate for " + target + " has a problem: " + error + ". "
                    + "Renew it with your hosting provider or certificate authority, and turn on "
                    + "automatic renewal if they offer it.";
        }
        if (code >= 500) {
            return target + " answered with a server error (HTTP " + code + "), so the website is reachable "
                    + "but the application behind it is failing. Check the server or hosting status page "
                    + "and the application logs.";
        }
        if (code == 404) {
            return target + " answered with 'not found' (HTTP 404). The server is up, but this page does not "
                    + "exist at that address. Check whether the page was moved or deleted, or whether the "
                    + "monitored URL is wrong.";
        }
        if (code >= 400) {
            return target + " refused the request (HTTP " + code + "). The server is up, but access to this "
                    + "address is blocked or restricted. Check access rules and the monitored URL.";
        }
        if (lower.contains("resolve")) {
            return "The domain name of " + target + " could not be resolved, so the check never reached a "
                    + "server. Check that the domain has not expired and that its DNS records are correct "
                    + "at your domain provider.";
        }
        if (lower.contains("timeout") || lower.contains("timed out")) {
            return target + " did not answer in time. The server may be overloaded, offline, or blocked by a "
                    + "firewall. Check that the server is running and reachable.";
        }
        return "The check for " + target + " failed: " + (error.isEmpty() ? "unknown error" : error) + ". "
                + "Check that the service is running and reachable.";
    }
}
