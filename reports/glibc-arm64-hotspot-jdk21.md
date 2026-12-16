---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 11:44:25 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 39 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 88 |
| Sample Rate | 1.47/sec |
| Health Score | 92% |
| Threads | 9 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 11 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (2 unique values: 39-44 cores)</summary>

```
1797439114 39
1797439119 39
1797439124 39
1797439129 39
1797439134 44
1797439139 44
1797439144 44
1797439149 44
1797439154 44
1797439159 44
1797439164 44
1797439169 44
1797439174 44
1797439179 44
1797439184 44
1797439189 44
1797439194 44
1797439199 44
1797439204 44
1797439209 44
```
</details>

---

