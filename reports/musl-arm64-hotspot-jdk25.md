---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 06:35:31 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 32 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 80 |
| Sample Rate | 1.33/sec |
| Health Score | 83% |
| Threads | 10 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 7 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (1 unique values: 32-32 cores)</summary>

```
1797420568 32
1797420573 32
1797420578 32
1797420583 32
1797420588 32
1797420593 32
1797420598 32
1797420603 32
1797420608 32
1797420613 32
1797420618 32
1797420623 32
1797420628 32
1797420633 32
1797420638 32
1797420643 32
1797420648 32
1797420653 32
1797420658 32
1797420663 32
```
</details>

---

