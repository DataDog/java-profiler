---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-14 09:55:12 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 52 |
| CPU Cores (end) | 39 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 57 |
| Sample Rate | 0.95/sec |
| Health Score | 59% |
| Threads | 10 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 10 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (4 unique values: 39-62 cores)</summary>

```
1797259498 52
1797259503 52
1797259508 52
1797259513 52
1797259518 52
1797259523 52
1797259528 52
1797259533 52
1797259538 52
1797259543 52
1797259548 52
1797259553 52
1797259558 52
1797259563 52
1797259568 50
1797259573 50
1797259578 62
1797259583 62
1797259588 62
1797259593 62
```
</details>

---

