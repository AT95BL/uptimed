package dev.uptimed.insight;

import org.springframework.data.jpa.repository.JpaRepository;

import java.util.List;
import java.util.Optional;

public interface IncidentRepository extends JpaRepository<Incident, Long> {

    Optional<Incident> findFirstByMonitorAndTypeAndStatusOrderByOpenedAtDesc(
            String monitor, String type, Incident.Status status);

    List<Incident> findAllByOrderByOpenedAtDesc();
}
