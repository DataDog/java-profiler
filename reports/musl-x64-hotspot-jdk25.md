---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 06:00:52 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 86 |
| CPU Cores (end) | 82 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 85 |
| Sample Rate | 1.42/sec |
| Health Score | 89% |
| Threads | 12 |
| Allocations | 45 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 10 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (4 unique values: 80-89 cores)</summary>

```
1796900075 86
1796900080 86
1796900085 86
1796900090 86
1796900095 86
1796900100 89
1796900105 89
1796900110 80
1796900115 80
1796900120 80
1796900125 80
1796900130 80
1796900135 82
1796900141 82
1796900146 82
1796900151 82
1796900156 82
1796900161 82
1796900166 82
1796900171 82
```
</details>

---

