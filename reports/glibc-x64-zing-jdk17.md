---
layout: default
title: glibc-x64-zing-jdk17
---

## glibc-x64-zing-jdk17 - ⚠️ QUARANTINED (non-gating)

**Date:** 2026-12-10 14:16:03 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 72 |
| CPU Cores (end) | 94 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ⚠️
| Metric | Value |
|--------|-------|
| Status | QUARANTINED |
| CPU Samples | 107 |
| Sample Rate | 1.78/sec |
| Health Score | 111% |
| Threads | 0 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ⚠️
| Metric | Value |
|--------|-------|
| Status | QUARANTINED |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 0 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (4 unique values: 72-94 cores)</summary>

```
1796929900 72
1796929905 72
1796929910 72
1796929915 75
1796929920 75
1796929925 75
1796929930 75
1796929935 75
1796929940 75
1796929945 75
1796929950 77
1796929955 77
1796929960 77
1796929965 77
1796929970 77
1796929975 77
1796929980 75
1796929985 75
1796929990 75
1796929995 94
```
</details>

---

