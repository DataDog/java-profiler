---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 07:50:29 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 98 |
| Sample Rate | 1.63/sec |
| Health Score | 102% |
| Threads | 10 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 34 |
| Sample Rate | 0.57/sec |
| Health Score | 36% |
| Threads | 11 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (3 unique values: 59-64 cores)</summary>

```
1796993159 64
1796993164 64
1796993169 64
1796993174 64
1796993179 64
1796993184 64
1796993189 64
1796993194 64
1796993199 64
1796993204 62
1796993209 62
1796993214 62
1796993219 62
1796993224 62
1796993230 62
1796993235 62
1796993240 62
1796993245 62
1796993250 62
1796993255 62
```
</details>

---

