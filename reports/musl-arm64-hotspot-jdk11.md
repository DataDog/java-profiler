---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 10:41:05 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 41 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 95 |
| Sample Rate | 1.58/sec |
| Health Score | 99% |
| Threads | 10 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 9 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (3 unique values: 41-64 cores)</summary>

```
1797608152 41
1797608157 41
1797608162 41
1797608167 41
1797608172 41
1797608177 41
1797608182 41
1797608187 41
1797608192 46
1797608197 46
1797608202 46
1797608207 46
1797608212 46
1797608217 46
1797608222 46
1797608227 46
1797608232 64
1797608237 64
1797608242 64
1797608247 64
```
</details>

---

