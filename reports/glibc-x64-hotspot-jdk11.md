---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-15 15:13:36 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 49 |
| CPU Cores (end) | 60 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 11 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 7 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (4 unique values: 41-58 cores)</summary>

```
1797365145 49
1797365150 49
1797365155 49
1797365160 49
1797365165 49
1797365170 49
1797365175 49
1797365180 49
1797365185 49
1797365190 58
1797365195 58
1797365200 58
1797365205 58
1797365210 58
1797365215 58
1797365220 58
1797365226 58
1797365231 58
1797365236 58
1797365241 50
```
</details>

---

