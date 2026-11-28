package dev.uptimed.insight;

import com.fasterxml.jackson.databind.JsonNode;

/** Turns a raw uptimed event into a plain-language explanation. */
public interface Explainer {
    String explain(JsonNode event) throws Exception;
}
