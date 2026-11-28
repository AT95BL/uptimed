package dev.uptimed.insight;

import com.fasterxml.jackson.databind.JsonNode;
import org.springframework.http.ResponseEntity;
import org.springframework.web.bind.annotation.GetMapping;
import org.springframework.web.bind.annotation.PostMapping;
import org.springframework.web.bind.annotation.RequestBody;
import org.springframework.web.bind.annotation.RequestMapping;
import org.springframework.web.bind.annotation.RestController;

import java.util.List;
import java.util.Map;

@RestController
@RequestMapping("/api")
public class EventController {

    private final IncidentService service;

    public EventController(IncidentService service) {
        this.service = service;
    }

    /** Receives one event from uptimed (see docs/event-format.md). */
    @PostMapping("/events")
    public ResponseEntity<?> receive(@RequestBody JsonNode event) {
        try {
            return service.handle(event)
                    .<ResponseEntity<?>>map(ResponseEntity::ok)
                    .orElseGet(() -> ResponseEntity.ok(Map.of("status", "no open incident to resolve")));
        } catch (IllegalArgumentException e) {
            return ResponseEntity.badRequest().body(Map.of("error", e.getMessage()));
        }
    }

    @GetMapping("/incidents")
    public List<Incident> incidents() {
        return service.list();
    }
}
