package dev.uptimed.insight;

import com.fasterxml.jackson.databind.JsonNode;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;
import org.springframework.stereotype.Service;

import java.time.Instant;
import java.util.List;
import java.util.Optional;

@Service
public class IncidentService {

    private static final Logger log = LoggerFactory.getLogger(IncidentService.class);

    private final IncidentRepository repository;
    private final GeminiExplainer gemini;
    private final TemplateExplainer template;

    public IncidentService(IncidentRepository repository, GeminiExplainer gemini, TemplateExplainer template) {
        this.repository = repository;
        this.gemini = gemini;
        this.template = template;
    }

    public Optional<Incident> handle(JsonNode event) {
        String kind = event.path("event").asText("");
        String monitor = event.path("monitor").asText("");
        String type = event.path("type").asText("");
        if (monitor.isBlank() || type.isBlank()) {
            throw new IllegalArgumentException("event must contain 'monitor' and 'type'");
        }

        return switch (kind) {
            case "down" -> Optional.of(open(event, monitor, type));
            case "recovered" -> resolve(monitor, type);
            default -> throw new IllegalArgumentException("unknown event kind: '" + kind + "'");
        };
    }

    public List<Incident> list() {
        return repository.findAllByOrderByOpenedAtDesc();
    }

    private Incident open(JsonNode event, String monitor, String type) {
        // Idempotent: a repeated 'down' event for an already-open incident changes nothing.
        Optional<Incident> existing = repository
                .findFirstByMonitorAndTypeAndStatusOrderByOpenedAtDesc(monitor, type, Incident.Status.OPEN);
        if (existing.isPresent()) {
            return existing.get();
        }

        Incident incident = new Incident(
                monitor, type,
                event.path("target").asText(""),
                event.path("check").path("error").asText(""),
                Instant.now());

        if (gemini.isConfigured()) {
            try {
                incident.setExplanation(gemini.explain(event), "gemini");
            } catch (Exception e) {
                log.warn("Gemini call failed, using template explanation: {}", e.toString());
            }
        }
        if (incident.getExplanation() == null) {
            incident.setExplanation(template.explain(event), "template");
        }
        return repository.save(incident);
    }

    private Optional<Incident> resolve(String monitor, String type) {
        Optional<Incident> open = repository
                .findFirstByMonitorAndTypeAndStatusOrderByOpenedAtDesc(monitor, type, Incident.Status.OPEN);
        open.ifPresent(i -> {
            i.resolve(Instant.now());
            repository.save(i);
        });
        return open;
    }
}
