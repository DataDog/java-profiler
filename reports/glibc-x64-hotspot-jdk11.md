---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 18:14:01 EST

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
| CPU Cores (start) | 47 |
| CPU Cores (end) | 76 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 10 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 10 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (3 unique values: 47-76 cores)</summary>

```
1797635156 47
1797635161 47
1797635166 47
1797635171 47
1797635176 59
1797635181 59
1797635186 59
1797635191 59
1797635196 59
1797635201 59
1797635206 59
1797635211 59
1797635216 76
1797635221 76
1797635226 76
1797635231 76
1797635236 76
1797635241 76
1797635246 76
1797635251 76
```
</details>

---

