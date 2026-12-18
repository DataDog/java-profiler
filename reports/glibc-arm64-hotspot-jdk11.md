---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 18:14:00 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 95 |
| Sample Rate | 1.58/sec |
| Health Score | 99% |
| Threads | 9 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 9 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (3 unique values: 25-30 cores)</summary>

```
1797635180 30
1797635186 30
1797635191 30
1797635196 30
1797635201 30
1797635206 30
1797635211 28
1797635216 28
1797635221 28
1797635226 28
1797635231 28
1797635236 28
1797635241 28
1797635246 28
1797635251 25
1797635256 25
1797635261 25
1797635266 25
1797635271 25
1797635276 25
```
</details>

---

