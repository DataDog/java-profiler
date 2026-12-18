---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-17 20:05:38 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 63 |
| CPU Cores (end) | 73 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 132 |
| Sample Rate | 2.20/sec |
| Health Score | 138% |
| Threads | 10 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 8 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (6 unique values: 63-82 cores)</summary>

```
1797555647 63
1797555652 63
1797555657 63
1797555663 63
1797555668 63
1797555673 82
1797555678 82
1797555683 70
1797555688 70
1797555693 70
1797555698 72
1797555703 72
1797555708 72
1797555713 72
1797555718 72
1797555723 72
1797555728 72
1797555733 72
1797555738 75
1797555743 75
```
</details>

---

