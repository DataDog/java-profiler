---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 10:21:26 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 85 |
| CPU Cores (end) | 77 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 75 |
| Sample Rate | 1.25/sec |
| Health Score | 78% |
| Threads | 11 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 9 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (3 unique values: 77-87 cores)</summary>

```
1797002234 85
1797002239 85
1797002244 85
1797002249 85
1797002254 85
1797002259 87
1797002264 87
1797002269 87
1797002274 87
1797002279 87
1797002284 87
1797002289 87
1797002294 87
1797002299 87
1797002304 87
1797002309 87
1797002314 87
1797002319 87
1797002324 87
1797002329 77
```
</details>

---

