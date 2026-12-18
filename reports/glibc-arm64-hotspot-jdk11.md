---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 10:24:28 EST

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
| CPU Samples | 88 |
| Sample Rate | 1.47/sec |
| Health Score | 92% |
| Threads | 8 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 32 |
| Sample Rate | 0.53/sec |
| Health Score | 33% |
| Threads | 9 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797607192 30
1797607197 30
1797607202 30
1797607207 30
1797607212 30
1797607217 30
1797607222 30
1797607227 30
1797607232 30
1797607237 30
1797607242 30
1797607247 30
1797607252 30
1797607257 30
1797607262 30
1797607267 30
1797607272 30
1797607277 30
1797607282 30
1797607287 30
```
</details>

---

