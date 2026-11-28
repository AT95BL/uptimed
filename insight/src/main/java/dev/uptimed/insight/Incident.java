package dev.uptimed.insight;

import jakarta.persistence.Column;
import jakarta.persistence.Entity;
import jakarta.persistence.EnumType;
import jakarta.persistence.Enumerated;
import jakarta.persistence.GeneratedValue;
import jakarta.persistence.GenerationType;
import jakarta.persistence.Id;

import java.time.Instant;

@Entity
public class Incident {

    public enum Status { OPEN, RESOLVED }

    @Id
    @GeneratedValue(strategy = GenerationType.IDENTITY)
    private Long id;

    private String monitor;
    private String type;
    private String target;

    @Enumerated(EnumType.STRING)
    private Status status = Status.OPEN;

    private Instant openedAt;
    private Instant resolvedAt;

    @Column(length = 2000)
    private String error;

    @Column(length = 8000)
    private String explanation;

    /** "gemini" or "template", so the UI can be honest about where a text came from. */
    private String explanationSource;

    protected Incident() { }   // required by JPA

    public Incident(String monitor, String type, String target, String error, Instant openedAt) {
        this.monitor = monitor;
        this.type = type;
        this.target = target;
        this.error = error;
        this.openedAt = openedAt;
    }

    public void setExplanation(String explanation, String source) {
        this.explanation = explanation;
        this.explanationSource = source;
    }

    public void resolve(Instant when) {
        this.status = Status.RESOLVED;
        this.resolvedAt = when;
    }

    public Long getId() { return id; }
    public String getMonitor() { return monitor; }
    public String getType() { return type; }
    public String getTarget() { return target; }
    public Status getStatus() { return status; }
    public Instant getOpenedAt() { return openedAt; }
    public Instant getResolvedAt() { return resolvedAt; }
    public String getError() { return error; }
    public String getExplanation() { return explanation; }
    public String getExplanationSource() { return explanationSource; }
}
