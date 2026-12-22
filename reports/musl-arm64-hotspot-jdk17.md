---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-22 09:40:42 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 12 |
| CPU Cores (end) | 12 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 76 |
| Sample Rate | 1.27/sec |
| Health Score | 79% |
| Threads | 9 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 8 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (2 unique values: 12-44 cores)</summary>

```
1797950139 12
1797950144 12
1797950149 12
1797950154 12
1797950159 44
1797950164 44
1797950169 44
1797950174 44
1797950179 44
1797950184 44
1797950189 44
1797950194 44
1797950199 44
1797950204 44
1797950209 44
1797950214 44
1797950219 12
1797950224 12
1797950229 12
1797950234 12
```
</details>

---

