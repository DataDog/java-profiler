---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 05:38:08 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 96 |
| CPU Cores (end) | 74 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 125 |
| Sample Rate | 2.08/sec |
| Health Score | 130% |
| Threads | 10 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 6 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (2 unique values: 74-96 cores)</summary>

```
1797589946 96
1797589951 96
1797589956 96
1797589961 96
1797589966 96
1797589971 96
1797589976 96
1797589981 96
1797589986 96
1797589991 96
1797589996 96
1797590001 96
1797590006 96
1797590011 96
1797590016 96
1797590021 96
1797590026 96
1797590031 96
1797590036 96
1797590041 96
```
</details>

---

